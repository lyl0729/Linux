#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "client.h"

// 接收线程函数
static void *client_recv_thread(void *arg)
{
    Client *client = (Client *)arg;
    char buffer[MAX_BUFFER_SIZE];
    ssize_t buffer_len = 0;
    int n;

    printf("Receive thread started\n");

    while (client_get_state(client) != CLIENT_STATE_DISCONNECTED) {
        // 读取数据
        n = read(client->sock_fd, buffer + buffer_len, sizeof(buffer) - buffer_len);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // 非阻塞模式下没有数据，继续等待
                usleep(1000);
                continue;
            } else {
                // 读取错误
                perror("read");
                break;
            }
        } else if (n == 0) {
            // 服务器关闭连接
            printf("Server disconnected\n");
            break;
        }

        buffer_len += n;
        printf("DEBUG: Received %d bytes, buffer_len: %zd\n", n, buffer_len);

        // 解析消息
        while ((size_t)buffer_len >= sizeof(Message)) {
            Message *msg = (Message *)buffer;
            uint32_t msg_type = ntohl(msg->type);
            uint32_t msg_len = ntohl(msg->length);
            uint32_t total_len = sizeof(Message) + msg_len;

            printf("DEBUG: Processing message - type: %d, len: %d, total_len: %d, buffer_len: %zd\n", msg_type, msg_len, total_len, buffer_len);

            if ((size_t)buffer_len < total_len) {
                // 消息不完整，需要更多数据
                printf("DEBUG: Message incomplete - need %d, have %zd\n", total_len, buffer_len);
                break;
            }

            // 处理消息
            switch (msg_type) {
                case MSG_LOGIN_RESPONSE: {
                    if (msg_len == sizeof(LoginResponse)) {
                        LoginResponse *resp = (LoginResponse *)msg->data;
                        printf("DEBUG: Login response - success: %d, message: %s, user_id: %d\n", resp->success, resp->message, resp->user_id);
                        if (resp->success) {
                            // 保存用户ID
                            client->user_id = resp->user_id;
                            // 设置默认昵称
                            if (strlen(client->nickname) == 0) {
                                strcpy(client->nickname, client->username);
                            }
                            printf("Login successful! Welcome, %s\n", client->nickname);
                            client_set_state(client, CLIENT_STATE_LOGGED_IN);
                        } else {
                            printf("Login failed: %s\n", resp->message);
                            // 登录失败也要更新状态，让client_login函数能够返回
                            client_set_state(client, CLIENT_STATE_CONNECTED);
                        }
                    } else {
                        printf("ERROR: Invalid login response length: %d, expected: %zu\n", msg_len, sizeof(LoginResponse));
                        // 消息格式错误也要更新状态
                        client_set_state(client, CLIENT_STATE_CONNECTED);
                    }
                    break;
                }
                case MSG_REGISTER_RESPONSE: {
                    if (msg_len == sizeof(RegisterResponse)) {
                        RegisterResponse *resp = (RegisterResponse *)msg->data;
                        if (resp->success) {
                            printf("Registration successful! You can now login.\n");
                        } else {
                            printf("Registration failed: %s\n", resp->message);
                        }
                    } else {
                        printf("ERROR: Invalid register response length: %d, expected: %zu\n", msg_len, sizeof(RegisterResponse));
                    }
                    // 注册响应处理完成后，确保状态正确，让client_register函数能够返回
                    client_set_state(client, CLIENT_STATE_CONNECTED);
                    break;
                }
                case MSG_CHAT: {
                    if (msg_len == sizeof(ChatMessage)) {
                        ChatMessage *chat_msg = (ChatMessage *)msg->data;
                        printf("[%s] %s\n", chat_msg->sender_name, chat_msg->content);
                    } else {
                        printf("ERROR: Invalid chat message length: %d, expected: %zu\n", msg_len, sizeof(ChatMessage));
                    }
                    break;
                }
                case MSG_SYSTEM_BROADCAST: {
                    // 系统广播是字符串，不需要检查长度
                    char *broadcast = (char *)msg->data;
                    printf("[SYSTEM] %s\n", broadcast);
                    break;
                }
                case MSG_GAME_RESPONSE: {
                    if (msg_len == sizeof(GameResponse)) {
                        GameResponse *resp = (GameResponse *)msg->data;
                        printf("[SYSTEM] %s\n", resp->message);
                    } else {
                        printf("ERROR: Invalid game response length: %d, expected: %zu\n", msg_len, sizeof(GameResponse));
                    }
                    break;
                }
                default:
                    printf("Received unknown message type: %d\n", msg_type);
                    break;
            }

            // 移动缓冲区
            buffer_len -= total_len;
            if (buffer_len > 0) {
                memmove(buffer, buffer + total_len, buffer_len);
            }
            printf("DEBUG: After processing, buffer_len: %zd\n", buffer_len);
        }
    }

    // 连接断开，更新状态
    client_set_state(client, CLIENT_STATE_DISCONNECTED);
    if (client->sock_fd != -1) {
        close(client->sock_fd);
        client->sock_fd = -1;
    }

    printf("Receive thread exited\n");
    return NULL;
}

// 创建客户端
Client *client_create(const char *server_ip, int server_port)
{
    Client *client = (Client *)malloc(sizeof(Client));
    if (!client) {
        perror("malloc");
        return NULL;
    }

    // 初始化客户端
    client->sock_fd = -1;
    strcpy(client->server_ip, server_ip);
    client->server_port = server_port;
    client->state = CLIENT_STATE_DISCONNECTED;
    client->user_id = 0;
    memset(client->username, 0, sizeof(client->username));
    memset(client->nickname, 0, sizeof(client->nickname));

    // 初始化互斥锁和条件变量
    if (pthread_mutex_init(&client->send_lock, NULL) != 0 ||
        pthread_mutex_init(&client->state_lock, NULL) != 0 ||
        pthread_cond_init(&client->state_cond, NULL) != 0) {
        perror("pthread_init");
        free(client);
        return NULL;
    }

    return client;
}

// 连接服务器
int client_connect(Client *client)
{
    if (!client) {
        return -1;
    }

    // 创建套接字
    client->sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client->sock_fd < 0) {
        perror("socket");
        return -1;
    }

    // 设置服务器地址
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(client->server_ip);
    server_addr.sin_port = htons(client->server_port);

    // 连接服务器
    client_set_state(client, CLIENT_STATE_CONNECTING);
    if (connect(client->sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(client->sock_fd);
        client->sock_fd = -1;
        client_set_state(client, CLIENT_STATE_DISCONNECTED);
        return -1;
    }

    // 设置套接字为非阻塞
    int flags = fcntl(client->sock_fd, F_GETFL, 0);
    if (flags < 0) {
        perror("fcntl");
        close(client->sock_fd);
        client->sock_fd = -1;
        client_set_state(client, CLIENT_STATE_DISCONNECTED);
        return -1;
    }
    if (fcntl(client->sock_fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        perror("fcntl");
        close(client->sock_fd);
        client->sock_fd = -1;
        client_set_state(client, CLIENT_STATE_DISCONNECTED);
        return -1;
    }

    // 启动接收线程
    if (pthread_create(&client->recv_thread, NULL, client_recv_thread, client) != 0) {
        perror("pthread_create");
        close(client->sock_fd);
        client->sock_fd = -1;
        client_set_state(client, CLIENT_STATE_DISCONNECTED);
        return -1;
    }

    client_set_state(client, CLIENT_STATE_CONNECTED);
    printf("Connected to server %s:%d\n", client->server_ip, client->server_port);

    return 0;
}

// 断开连接
int client_disconnect(Client *client)
{
    if (!client) {
        return -1;
    }

    if (client->sock_fd != -1) {
        // 关闭套接字
        close(client->sock_fd);
        client->sock_fd = -1;

        // 等待接收线程退出
        if (client_get_state(client) != CLIENT_STATE_DISCONNECTED) {
            pthread_join(client->recv_thread, NULL);
        }
    }

    client_set_state(client, CLIENT_STATE_DISCONNECTED);
    printf("Disconnected from server\n");

    return 0;
}

// 销毁客户端
void client_destroy(Client *client)
{
    if (!client) {
        return;
    }

    // 断开连接
    client_disconnect(client);

    // 销毁互斥锁和条件变量
    pthread_mutex_destroy(&client->send_lock);
    pthread_mutex_destroy(&client->state_lock);
    pthread_cond_destroy(&client->state_cond);

    // 释放内存
    free(client);
}

// 发送消息
int client_send_message(Client *client, MessageType type, void *data, int data_len)
{
    if (!client || client->sock_fd < 0) {
        return -1;
    }

    // 构建消息
    Message *msg = (Message *)malloc(sizeof(Message) + data_len);
    if (!msg) {
        perror("malloc");
        return -1;
    }

    msg->type = htonl(type);
    msg->length = htonl(data_len);
    memcpy(msg->data, data, data_len);

    // 发送消息
    pthread_mutex_lock(&client->send_lock);
    int total_sent = 0;
    int bytes_left = sizeof(Message) + data_len;
    while (total_sent < bytes_left) {
        int n = write(client->sock_fd, (char *)msg + total_sent, bytes_left - total_sent);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // 非阻塞模式下无法立即发送，稍后重试
                usleep(1000);
                continue;
            } else {
                // 发送错误
                perror("write");
                pthread_mutex_unlock(&client->send_lock);
                free(msg);
                return -1;
            }
        } else if (n == 0) {
            // 连接关闭
            pthread_mutex_unlock(&client->send_lock);
            free(msg);
            return -1;
        }
        total_sent += n;
        bytes_left -= n;
    }
    pthread_mutex_unlock(&client->send_lock);

    free(msg);
    return total_sent;
}

// 登录
int client_login(Client *client, const char *username, const char *password)
{
    if (!client || client_get_state(client) != CLIENT_STATE_CONNECTED) {
        return -1;
    }

    // 构建登录请求
    LoginRequest req;
    strcpy(req.username, username);
    strcpy(req.password, password);
    strcpy(client->username, username);

    // 发送登录请求
    if (client_send_message(client, MSG_LOGIN_REQUEST, &req, sizeof(req)) < 0) {
        return -1;
    }

    // 保存原始状态，用于检测状态变化
    ClientState original_state = client_get_state(client);
    
    // 等待登录响应（最多等待5秒）
    pthread_mutex_lock(&client->state_lock);
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += 5;
    
    // 等待状态变化，无论是登录成功还是失败
    while (client_get_state(client) == original_state) {
        if (pthread_cond_timedwait(&client->state_cond, &client->state_lock, &ts) == ETIMEDOUT) {
            pthread_mutex_unlock(&client->state_lock);
            return -1; // 登录超时
        }
    }
    
    // 检查最终状态
    ClientState final_state = client_get_state(client);
    pthread_mutex_unlock(&client->state_lock);
    
    // 如果状态是登录成功，返回0；否则返回-1
    return (final_state == CLIENT_STATE_LOGGED_IN) ? 0 : -1;
}

// 注册
int client_register(Client *client, const char *username, const char *password, const char *nickname)
{
    if (!client || client_get_state(client) != CLIENT_STATE_CONNECTED) {
        return -1;
    }

    // 构建注册请求
    RegisterRequest req;
    strcpy(req.username, username);
    strcpy(req.password, password);
    strcpy(req.nickname, nickname);
    strcpy(client->username, username);
    strcpy(client->nickname, nickname);

    // 发送注册请求
    if (client_send_message(client, MSG_REGISTER_REQUEST, &req, sizeof(req)) < 0) {
        return -1;
    }

    // 保存原始状态，用于检测状态变化
    ClientState original_state = client_get_state(client);
    
    // 等待注册响应（最多等待5秒）
    pthread_mutex_lock(&client->state_lock);
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += 5;
    
    // 等待状态变化
    while (client_get_state(client) == original_state) {
        if (pthread_cond_timedwait(&client->state_cond, &client->state_lock, &ts) == ETIMEDOUT) {
            pthread_mutex_unlock(&client->state_lock);
            return -1; // 注册超时
        }
    }
    
    pthread_mutex_unlock(&client->state_lock);
    
    return 0;
}

// 获取客户端状态
ClientState client_get_state(Client *client)
{
    if (!client) {
        return CLIENT_STATE_DISCONNECTED;
    }

    pthread_mutex_lock(&client->state_lock);
    ClientState state = client->state;
    pthread_mutex_unlock(&client->state_lock);

    return state;
}

// 设置客户端状态
void client_set_state(Client *client, ClientState state)
{
    if (!client) {
        return;
    }

    pthread_mutex_lock(&client->state_lock);
    client->state = state;
    pthread_cond_broadcast(&client->state_cond);
    pthread_mutex_unlock(&client->state_lock);
}
