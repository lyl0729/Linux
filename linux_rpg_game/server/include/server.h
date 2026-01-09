#ifndef SERVER_H
#define SERVER_H

#include <sys/epoll.h>
#include "thread_pool.h"
#include "common.h"

// 客户端连接结构体
typedef struct {
    int fd;                     // 客户端套接字
    uint32_t user_id;           // 用户ID
    char username[MAX_USERNAME_LEN];
    char nickname[MAX_NICKNAME_LEN];
    uint32_t room_id;           // 当前房间ID
    uint32_t status;            // 客户端状态
    char buffer[MAX_BUFFER_SIZE]; // 接收缓冲区
    int buffer_len;             // 缓冲区数据长度
} Client;

// 服务器结构体
typedef struct {
    int listen_fd;              // 监听套接字
    int epoll_fd;               // epoll文件描述符
    struct epoll_event *events; // epoll事件数组
    int max_events;             // 最大事件数
    int max_clients;            // 最大客户端数
    Client *clients;            // 客户端数组
    ThreadPool *thread_pool;    // 线程池
    pthread_mutex_t clients_lock; // 客户端数组锁
    uint32_t next_user_id;      // 下一个用户ID
} Server;

// 服务器API
Server *server_create(int port, int max_clients, int thread_count, int queue_size);
int server_start(Server *server);
int server_stop(Server *server);
void server_destroy(Server *server);

// 客户端处理函数
void handle_client(void *arg);

#endif // SERVER_H
