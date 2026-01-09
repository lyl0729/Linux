#ifndef CLIENT_H
#define CLIENT_H

#include <stdint.h>
#include <pthread.h>
#include "common.h"

// 客户端状态
typedef enum {
    CLIENT_STATE_DISCONNECTED,
    CLIENT_STATE_CONNECTING,
    CLIENT_STATE_CONNECTED,
    CLIENT_STATE_LOGGED_IN,
    CLIENT_STATE_PLAYING
} ClientState;

// 客户端结构体
typedef struct {
    int sock_fd;                // 套接字文件描述符
    char server_ip[32];         // 服务器IP
    int server_port;            // 服务器端口
    ClientState state;          // 客户端状态
    uint32_t user_id;           // 用户ID
    char username[MAX_USERNAME_LEN];
    char nickname[MAX_NICKNAME_LEN];
    pthread_t recv_thread;      // 接收线程
    pthread_mutex_t send_lock;  // 发送锁
    pthread_cond_t state_cond;  // 状态条件变量
    pthread_mutex_t state_lock; // 状态锁
} Client;

// 客户端API
Client *client_create(const char *server_ip, int server_port);
int client_connect(Client *client);
int client_disconnect(Client *client);
void client_destroy(Client *client);

// 发送消息
int client_send_message(Client *client, MessageType type, void *data, int data_len);

// 登录注册
int client_login(Client *client, const char *username, const char *password);
int client_register(Client *client, const char *username, const char *password, const char *nickname);

// 获取客户端状态
ClientState client_get_state(Client *client);

// 设置客户端状态
void client_set_state(Client *client, ClientState state);

#endif // CLIENT_H
