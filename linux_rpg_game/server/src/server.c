#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <errno.h>
#include "server.h"
#include "user_manager.h"

// 设置套接字为非阻塞
static int set_nonblocking(int fd)
{
    int flags;
    if ((flags = fcntl(fd, F_GETFL, 0)) < 0) {
        return -1;
    }
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        return -1;
    }
    return 0;
}

// 发送消息给客户端
static int send_message(int fd, MessageType type, void *data, int data_len)
{
    Message *msg = (Message *)malloc(sizeof(Message) + data_len);
    if (!msg) {
        return -1;
    }

    msg->type = htonl(type);
    msg->length = htonl(data_len);
    memcpy(msg->data, data, data_len);

    int total_sent = 0;
    int bytes_left = sizeof(Message) + data_len;
    int n;

    while (total_sent < bytes_left) {
        n = send(fd, (char *)msg + total_sent, bytes_left - total_sent, 0);
        if (n == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // 非阻塞模式下没有数据可发，稍后再试
                usleep(1000);
                continue;
            } else {
                // 发送错误
                free(msg);
                return -1;
            }
        } else if (n == 0) {
            // 连接关闭
            free(msg);
            return -1;
        }
        total_sent += n;
        bytes_left -= n;
    }

    free(msg);
    return total_sent;
}

// 解析消息
static Message *parse_message(char *buffer, ssize_t buffer_len, int *consumed)
{
    if (buffer_len < (ssize_t)sizeof(Message)) {
        // 消息不完整，需要更多数据
        *consumed = 0;
        return NULL;
    }

    Message *msg = (Message *)buffer;
    uint32_t msg_len = ntohl(msg->length);
    uint32_t total_len = sizeof(Message) + msg_len;

    if (buffer_len < (ssize_t)total_len) {
        // 消息不完整，需要更多数据
        *consumed = 0;
        return NULL;
    }

    *consumed = total_len;
    return msg;
}

// 处理登录请求
static void handle_login_request(Client *client, LoginRequest *req)
{
    LoginResponse resp;
    User user;
    memset(&user, 0, sizeof(User)); // 初始化user结构体
    memset(&resp, 0, sizeof(LoginResponse)); // 初始化resp结构体
    
    printf("DEBUG: handle_login_request called, username: %s, password: %s\n", req->username, req->password);
    
    // 检查用户名和密码是否为空
    if (strlen(req->username) == 0 || strlen(req->password) == 0) {
        printf("DEBUG: Invalid username or password (empty)\n");
        resp.success = 0;
        strcpy(resp.message, "Invalid username or password");
        resp.user_id = 0;
    } else {
        int ret = user_login(req->username, req->password, &user);
        printf("DEBUG: user_login returned: %d\n", ret);

        if (ret == 0) {
            // 登录成功
            resp.success = 1;
            strcpy(resp.message, "Login successful");
            resp.user_id = user.user_id;
            
            // 更新客户端信息
            client->user_id = user.user_id;
            strcpy(client->username, user.username);
            strcpy(client->nickname, user.nickname);
            client->room_id = user.room_id;
            
            printf("User %s logged in successfully\n", user.username);
        } else if (ret == -1) {
            // 用户不存在
            resp.success = 0;
            strcpy(resp.message, "Username not found");
            resp.user_id = 0;
        } else {
            // 密码错误
            resp.success = 0;
            strcpy(resp.message, "Invalid password");
            resp.user_id = 0;
        }
    }

    printf("DEBUG: Sending login response, success: %d, message: %s, user_id: %d\n", resp.success, resp.message, resp.user_id);
    printf("DEBUG: LoginResponse size: %zu\n", sizeof(resp));
    
    // 发送响应
    int send_result = send_message(client->fd, MSG_LOGIN_RESPONSE, &resp, sizeof(resp));
    printf("DEBUG: send_message returned: %d\n", send_result);
    if (send_result < 0) {
        perror("DEBUG: send_message failed");
    } else {
        printf("DEBUG: send_message sent %d bytes\n", send_result);
    }
}

// 处理注册请求
static void handle_register_request(Client *client, RegisterRequest *req)
{
    RegisterResponse resp;
    User user;
    memset(&resp, 0, sizeof(resp));
    memset(&user, 0, sizeof(user));
    
    // 检查用户名和密码长度
    if (strlen(req->username) == 0 || strlen(req->password) == 0 || strlen(req->nickname) == 0) {
        resp.success = 0;
        strcpy(resp.message, "Username, password and nickname cannot be empty");
        send_message(client->fd, MSG_REGISTER_RESPONSE, &resp, sizeof(resp));
        return;
    }
    
    // 检查用户名和密码长度
    if (strlen(req->username) > MAX_USERNAME_LEN - 1 || strlen(req->password) > MAX_PASSWORD_LEN - 1 || strlen(req->nickname) > MAX_NICKNAME_LEN - 1) {
        resp.success = 0;
        strcpy(resp.message, "Username, password or nickname is too long");
        send_message(client->fd, MSG_REGISTER_RESPONSE, &resp, sizeof(resp));
        return;
    }
    
    int ret = user_register(req->username, req->password, req->nickname, ROLE_WARRIOR, &user);

    if (ret == 0) {
        // 注册成功
        resp.success = 1;
        strcpy(resp.message, "Register successful");
        printf("User %s registered successfully\n", user.username);
    } else if (ret == -1) {
        // 用户名已存在
        resp.success = 0;
        strcpy(resp.message, "Username already exists");
    } else {
        // 其他错误
        resp.success = 0;
        strcpy(resp.message, "Registration failed");
    }

    send_message(client->fd, MSG_REGISTER_RESPONSE, &resp, sizeof(resp));
}

// 处理聊天消息
static void handle_chat_message(Client * _client, ChatMessage *chat_msg)
{
    // 后续实现聊天消息的广播逻辑
    printf("Chat message from %s: %s\n", chat_msg->sender_name, chat_msg->content);
}

// 处理游戏命令
static void handle_game_command(Client *client, GameCommand *cmd)
{
    printf("Game command from user %d: %s\n", client->user_id, cmd->command);
    
    // 简单的游戏命令处理示例
    GameResponse resp;
    resp.user_id = client->user_id;
    resp.success = 1;
    
    if (strcmp(cmd->command, "status") == 0) {
        // 显示状态
        User *user = get_user_by_id(client->user_id);
        if (user) {
            snprintf(resp.message, sizeof(resp.message), 
                     "Status: Level %d, HP %d, Mana %d, Attack %d, Defense %d, Exp %d",
                     user->level, user->health, user->mana,
                     user->attack, user->defense, user->experience);
        } else {
            strcpy(resp.message, "User not found");
            resp.success = 0;
        }
    } else if (strncmp(cmd->command, "move ", 5) == 0) {
        // 移动命令
        const char *direction = cmd->command + 5;
        int dx = 0, dy = 0;
        
        if (strcmp(direction, "north") == 0 || strcmp(direction, "n") == 0) {
            dy = -1;
        } else if (strcmp(direction, "south") == 0 || strcmp(direction, "s") == 0) {
            dy = 1;
        } else if (strcmp(direction, "east") == 0 || strcmp(direction, "e") == 0) {
            dx = 1;
        } else if (strcmp(direction, "west") == 0 || strcmp(direction, "w") == 0) {
            dx = -1;
        } else {
            strcpy(resp.message, "Invalid direction. Use north, south, east, west or n, s, e, w.");
            resp.success = 0;
            send_message(client->fd, MSG_GAME_RESPONSE, &resp, sizeof(resp));
            return;
        }
        
        // 调用地图移动函数
        int ret = map_move(client->user_id, dx, dy);
        if (ret == 0) {
            snprintf(resp.message, sizeof(resp.message), 
                     "You moved %s successfully!", direction);
        } else {
            strcpy(resp.message, "Failed to move.");
            resp.success = 0;
        }
    } else if (strncmp(cmd->command, "attack ", 7) == 0) {
        // 攻击命令
        const char *target = cmd->command + 7;
        // 简化实现，实际项目中应实现完整的战斗系统
        snprintf(resp.message, sizeof(resp.message), 
                 "You attacked %s and dealt 15 damage!", target);
    } else if (strcmp(cmd->command, "skills") == 0) {
        // 显示技能
        strcpy(resp.message, "Your skills: Plasma Cannon(100-150dmg, 5s CD), Energy Shield(200 shield, 10s CD), Nano Repair(150 heal, 8s CD)");
    } else if (strncmp(cmd->command, "use ", 4) == 0) {
        // 使用技能
        const char *skill = cmd->command + 4;
        // 简化实现，实际项目中应实现完整的技能使用系统
        snprintf(resp.message, sizeof(resp.message), 
                 "You used %s successfully!", skill);
    } else if (strcmp(cmd->command, "inventory") == 0) {
        // 显示背包
        strcpy(resp.message, "Your inventory: Plasma Rifle(dmg 50-75), Energy Cell x3, Nanobots");
    } else if (strncmp(cmd->command, "equip ", 6) == 0) {
        // 装备物品
        const char *item = cmd->command + 6;
        // 简化实现，实际项目中应实现完整的装备系统
        snprintf(resp.message, sizeof(resp.message), 
                 "You equipped %s successfully!", item);
    } else if (strncmp(cmd->command, "unequip ", 8) == 0) {
        // 卸下物品
        const char *item = cmd->command + 8;
        // 简化实现，实际项目中应实现完整的卸下装备系统
        snprintf(resp.message, sizeof(resp.message), 
                 "You unequipped %s successfully!", item);
    } else if (strcmp(cmd->command, "quests") == 0) {
        // 显示任务
        strcpy(resp.message, "Your quests: ★ Defeat the Cyber Boss(25%), ◆ Collect 5 Tech Fragments(3/5), ◆ Rescue the Hostages(0/3)");
    } else if (strncmp(cmd->command, "accept ", 7) == 0) {
        // 接受任务
        const char *quest = cmd->command + 7;
        // 简化实现，实际项目中应实现完整的任务接受系统
        snprintf(resp.message, sizeof(resp.message), 
                 "You accepted quest: %s", quest);
    } else if (strncmp(cmd->command, "complete ", 10) == 0) {
        // 完成任务
        const char *quest = cmd->command + 10;
        // 简化实现，实际项目中应实现完整的任务完成系统
        snprintf(resp.message, sizeof(resp.message), 
                 "You completed quest: %s! Reward: +100 XP, +50 Gold", quest);
    } else if (strcmp(cmd->command, "explore") == 0) {
        // 探索命令
        int ret = map_explore(client->user_id, 1, 0, 0); // 简化实现，使用默认地图和位置
        if (ret == 0) {
            // 随机获得经验值
            int exp = rand() % 20 + 10;
            experience_add(client->user_id, exp);
            snprintf(resp.message, sizeof(resp.message), 
                     "You explored the area and found some useful items! +%d XP", exp);
        } else {
            strcpy(resp.message, "Failed to explore.");
            resp.success = 0;
        }
    } else if (strcmp(cmd->command, "help") == 0) {
        // 显示帮助信息
        strcpy(resp.message, "Available commands: status, move <direction>, attack <target>, skills, use <skill>, inventory, equip <item>, unequip <item>, quests, accept <quest>, complete <quest>, explore");
    } else {
        // 未知命令
        strcpy(resp.message, "Unknown command. Type 'help' for available commands.");
        resp.success = 0;
    }
    
    // 发送响应给客户端
    send_message(client->fd, MSG_GAME_RESPONSE, &resp, sizeof(resp));
}

// 处理客户端请求
void handle_client(void *arg)
{
    Client *client = (Client *)arg;
    int client_fd = client->fd; // 保存客户端fd，用于日志

    printf("Handling client %d, buffer len: %zd\n", client_fd, client->buffer_len);

    // 解析并处理所有完整的消息
    char *buffer = client->buffer;
    ssize_t buffer_len = client->buffer_len;
    int consumed = 0;
    Message *msg = NULL;

    while ((msg = parse_message(buffer, buffer_len, &consumed)) != NULL) {
        uint32_t msg_type = ntohl(msg->type);
        uint32_t msg_len = ntohl(msg->length);

        printf("Received message type: %d, length: %d\n", msg_type, msg_len);

        // 根据消息类型处理
        switch (msg_type) {
            case MSG_LOGIN_REQUEST:
                if (msg_len == sizeof(LoginRequest)) {
                    handle_login_request(client, (LoginRequest *)msg->data);
                }
                break;
            case MSG_REGISTER_REQUEST:
                if (msg_len == sizeof(RegisterRequest)) {
                    handle_register_request(client, (RegisterRequest *)msg->data);
                }
                break;
            case MSG_CHAT:
                if (msg_len == sizeof(ChatMessage)) {
                    handle_chat_message(client, (ChatMessage *)msg->data);
                }
                break;
            case MSG_GAME_COMMAND:
                if (msg_len == sizeof(GameCommand)) {
                    handle_game_command(client, (GameCommand *)msg->data);
                }
                break;
            default:
                printf("Unknown message type: %d\n", msg_type);
                break;
        }

        // 移动缓冲区，处理剩余数据
        buffer_len -= consumed;
        if (buffer_len > 0) {
            memmove(buffer, buffer + consumed, buffer_len);
        }
        
        // 更新临时缓冲区长度
        client->buffer_len = buffer_len;
    }
    
    // 释放客户端副本内存
    free(client);
    printf("Finished handling client %d\n", client_fd);
}

// 接受新连接
static void accept_connection(Server *server)
{
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    int client_fd;

    // 接受新连接
    client_fd = accept(server->listen_fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd < 0) {
        perror("accept");
        return;
    }

    // 设置客户端套接字为非阻塞
    if (set_nonblocking(client_fd) < 0) {
        close(client_fd);
        return;
    }

    // 查找空闲客户端槽位
    int i;
    pthread_mutex_lock(&server->clients_lock);
    for (i = 0; i < server->max_clients; i++) {
        if (server->clients[i].fd == -1) {
            // 初始化客户端信息
            server->clients[i].fd = client_fd;
            server->clients[i].user_id = 0;
            memset(server->clients[i].username, 0, sizeof(server->clients[i].username));
            memset(server->clients[i].nickname, 0, sizeof(server->clients[i].nickname));
            server->clients[i].room_id = 0;
            server->clients[i].status = 0;
            memset(server->clients[i].buffer, 0, sizeof(server->clients[i].buffer));
            server->clients[i].buffer_len = 0;
            break;
        }
    }
    pthread_mutex_unlock(&server->clients_lock);

    if (i == server->max_clients) {
        // 客户端已满
        close(client_fd);
        return;
    }

    // 注册epoll事件
    struct epoll_event event;
    event.data.fd = client_fd;
    event.events = EPOLLIN | EPOLLET | EPOLLRDHUP;
    if (epoll_ctl(server->epoll_fd, EPOLL_CTL_ADD, client_fd, &event) < 0) {
        perror("epoll_ctl: add");
        close(client_fd);
        pthread_mutex_lock(&server->clients_lock);
        server->clients[i].fd = -1;
        pthread_mutex_unlock(&server->clients_lock);
        return;
    }

    printf("New connection from %s:%d, assigned to slot %d\n", 
           inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port), i);
}

// 处理客户端数据
static void handle_client_data(Server *server, int client_fd)
{
    // 查找客户端
    int i;
    Client *client = NULL;
    pthread_mutex_lock(&server->clients_lock);
    for (i = 0; i < server->max_clients; i++) {
        if (server->clients[i].fd == client_fd) {
            client = &server->clients[i];
            break;
        }
    }
    pthread_mutex_unlock(&server->clients_lock);

    if (!client) {
        return;
    }

    // 读取数据
    int n;
    while (1) {
        n = read(client_fd, client->buffer + client->buffer_len, 
                 sizeof(client->buffer) - client->buffer_len);
        if (n < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // 非阻塞模式下没有更多数据
                break;
            } else {
                // 读取错误
                perror("read");
                goto close_client;
            }
        } else if (n == 0) {
            // 连接关闭
            goto close_client;
        }

        client->buffer_len += n;
    }

    // 为了避免线程安全问题，我们需要复制客户端缓冲区的数据到一个新的缓冲区
    // 然后将这个新的缓冲区传递给线程池
    Client *client_copy = (Client *)malloc(sizeof(Client));
    if (!client_copy) {
        fprintf(stderr, "Failed to allocate memory for client copy\n");
        return;
    }
    
    // 复制客户端数据
    memcpy(client_copy, client, sizeof(Client));
    
    // 将客户端请求提交到线程池
    if (thread_pool_add(server->thread_pool, handle_client, client_copy) < 0) {
        fprintf(stderr, "Failed to add task to thread pool\n");
        free(client_copy);
    }

    return;

close_client:
    // 关闭客户端连接
    printf("Client %d disconnected\n", client_fd);
    epoll_ctl(server->epoll_fd, EPOLL_CTL_DEL, client_fd, NULL);
    close(client_fd);
    pthread_mutex_lock(&server->clients_lock);
    client->fd = -1;
    pthread_mutex_unlock(&server->clients_lock);
}

// 创建服务器
Server *server_create(int port, int max_clients, int thread_count, int queue_size)
{
    Server *server = (Server *)malloc(sizeof(Server));
    if (!server) {
        perror("malloc");
        return NULL;
    }

    // 初始化服务器参数
    server->max_clients = max_clients;
    server->max_events = max_clients * 2;
    server->next_user_id = 1;

    // 创建监听套接字
    server->listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server->listen_fd < 0) {
        perror("socket");
        free(server);
        return NULL;
    }

    // 设置套接字选项
    int opt = 1;
    if (setsockopt(server->listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server->listen_fd);
        free(server);
        return NULL;
    }

    // 设置监听套接字为非阻塞
    if (set_nonblocking(server->listen_fd) < 0) {
        perror("set_nonblocking");
        close(server->listen_fd);
        free(server);
        return NULL;
    }

    // 绑定套接字
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(server->listen_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(server->listen_fd);
        free(server);
        return NULL;
    }

    // 开始监听
    if (listen(server->listen_fd, 128) < 0) {
        perror("listen");
        close(server->listen_fd);
        free(server);
        return NULL;
    }

    // 创建epoll实例
    server->epoll_fd = epoll_create1(0);
    if (server->epoll_fd < 0) {
        perror("epoll_create1");
        close(server->listen_fd);
        free(server);
        return NULL;
    }

    // 注册监听套接字到epoll
    struct epoll_event event;
    event.data.fd = server->listen_fd;
    event.events = EPOLLIN | EPOLLET;
    if (epoll_ctl(server->epoll_fd, EPOLL_CTL_ADD, server->listen_fd, &event) < 0) {
        perror("epoll_ctl: listen_fd");
        close(server->epoll_fd);
        close(server->listen_fd);
        free(server);
        return NULL;
    }

    // 分配epoll事件数组
    server->events = (struct epoll_event *)malloc(sizeof(struct epoll_event) * server->max_events);
    if (!server->events) {
        perror("malloc");
        close(server->epoll_fd);
        close(server->listen_fd);
        free(server);
        return NULL;
    }

    // 分配客户端数组
    server->clients = (Client *)malloc(sizeof(Client) * server->max_clients);
    if (!server->clients) {
        perror("malloc");
        free(server->events);
        close(server->epoll_fd);
        close(server->listen_fd);
        free(server);
        return NULL;
    }

    // 初始化客户端数组
    int i;
    for (i = 0; i < server->max_clients; i++) {
        server->clients[i].fd = -1;
    }

    // 初始化互斥锁
    if (pthread_mutex_init(&server->clients_lock, NULL) != 0) {
        perror("pthread_mutex_init");
        free(server->clients);
        free(server->events);
        close(server->epoll_fd);
        close(server->listen_fd);
        free(server);
        return NULL;
    }

    // 创建线程池
    server->thread_pool = thread_pool_create(thread_count, queue_size);
    if (!server->thread_pool) {
        perror("thread_pool_create");
        pthread_mutex_destroy(&server->clients_lock);
        free(server->clients);
        free(server->events);
        close(server->epoll_fd);
        close(server->listen_fd);
        free(server);
        return NULL;
    }

    printf("Server created on port %d, max clients: %d\n", port, max_clients);
    return server;
}

// 启动服务器
int server_start(Server *server)
{
    if (!server) {
        return -1;
    }

    printf("Server starting...\n");

    // 主事件循环
    while (1) {
        int nfds = epoll_wait(server->epoll_fd, server->events, server->max_events, -1);
        if (nfds < 0) {
            perror("epoll_wait");
            return -1;
        }

        int i;
        for (i = 0; i < nfds; i++) {
            if (server->events[i].data.fd == server->listen_fd) {
                // 新连接
                accept_connection(server);
            } else {
                // 客户端数据
                if (server->events[i].events & (EPOLLIN | EPOLLRDHUP)) {
                    handle_client_data(server, server->events[i].data.fd);
                }
            }
        }
    }

    return 0;
}

// 停止服务器
int server_stop(Server *server)
{
    if (!server) {
        return -1;
    }

    printf("Server stopping...\n");

    // 关闭监听套接字
    close(server->listen_fd);
    server->listen_fd = -1;

    // 关闭所有客户端连接
    int i;
    for (i = 0; i < server->max_clients; i++) {
        if (server->clients[i].fd != -1) {
            close(server->clients[i].fd);
            server->clients[i].fd = -1;
        }
    }

    return 0;
}

// 销毁服务器
void server_destroy(Server *server)
{
    if (!server) {
        return;
    }

    // 停止服务器
    server_stop(server);

    // 销毁线程池
    thread_pool_destroy(server->thread_pool, 1);

    // 关闭epoll
    close(server->epoll_fd);

    // 销毁互斥锁
    pthread_mutex_destroy(&server->clients_lock);

    // 释放内存
    free(server->clients);
    free(server->events);
    free(server);

    printf("Server destroyed\n");
}
