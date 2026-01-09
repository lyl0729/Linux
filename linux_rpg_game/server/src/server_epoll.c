#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define MAX_EVENTS 1024    // epoll最大监听事件数
#define SERVER_PORT 8888   // 服务器端口
#define THREAD_COUNT 4     // 线程池线程数
#define QUEUE_SIZE 1024    // 任务队列大小

// 1. 声明ThreadPool任务结构体（和thread_pool.c一致）
typedef struct {
    void (*function)(void *);
    void *argument;
} ThreadPoolTask;

// 2. 声明ThreadPool结构体（解决unknown type name ‘ThreadPool’）
typedef struct {
    pthread_mutex_t lock;
    pthread_cond_t notify;
    pthread_t *threads;
    ThreadPoolTask *queue;
    int thread_count;
    int queue_size;
    int head;
    int tail;
    int count;
    int shutdown;
} ThreadPool;

// 3. 声明thread_pool相关函数（解决隐式声明）
ThreadPool *thread_pool_create(int thread_count, int queue_size);
int thread_pool_add(ThreadPool *pool, void (*function)(void *), void *argument);
int thread_pool_destroy(ThreadPool *pool);

// 4. 声明user_auth相关函数（解决隐式声明）
void parse_client_data(int client_fd);
void user_auth_init();
void user_auth_destroy();


// 全局变量：epoll句柄、线程池指针
int epoll_fd;
ThreadPool *pool;

// ===================== 辅助函数：设置套接字为非阻塞 =====================
void set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

// ===================== 核心函数：处理客户端连接（线程池任务） =====================
void handle_client(void *arg) {
    int client_fd = *(int *)arg;
    free(arg); // 释放传入的内存

    // 解析客户端数据（复用user_auth.c的解析函数）
    parse_client_data(client_fd);

    // 检查是否收到"进入游戏"指令，保持连接（否则关闭）
    char buf[32] = {0};
    if (recv(client_fd, buf, sizeof(buf), MSG_PEEK) <= 0) {
        close(client_fd);
        fprintf(stdout, "[EPoll] 客户端%d断开连接\n", client_fd);
    }
}

// ===================== 核心函数：初始化epoll =====================
int init_epoll() {
    // 1. 创建epoll句柄
    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0) {
        perror("epoll_create1失败");
        return -1;
    }

    // 2. 创建服务器套接字
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket创建失败");
        return -1;
    }

    // 3. 设置端口复用
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    set_nonblocking(server_fd); // 非阻塞

    // 4. 绑定端口
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(SERVER_PORT);
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind失败");
        close(server_fd);
        return -1;
    }

    // 5. 监听
    if (listen(server_fd, 128) < 0) {
        perror("listen失败");
        close(server_fd);
        return -1;
    }

    // 6. 将服务器套接字加入epoll监听
    struct epoll_event ev;
    ev.events = EPOLLIN | EPOLLET; // 边缘触发
    ev.data.fd = server_fd;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &ev) < 0) {
        perror("epoll_ctl添加server_fd失败");
        close(server_fd);
        return -1;
    }

    printf("[EPoll] 服务器启动成功，端口=%d，epoll_fd=%d\n", SERVER_PORT, epoll_fd);
    return server_fd;
}

// ===================== 主函数：epoll+线程池循环 =====================
int main() {
    struct epoll_event events[MAX_EVENTS];
    int server_fd = init_epoll();
    if (server_fd < 0) {
        exit(1);
    }

    // 初始化用户认证模块
    user_auth_init();

    // 创建线程池（4个线程，队列大小1024）
    pool = thread_pool_create(THREAD_COUNT, QUEUE_SIZE);
    if (pool == NULL) {
        fprintf(stderr, "[主线程] 线程池创建失败！\n");
        close(server_fd);
        close(epoll_fd);
        exit(1);
    }

    // epoll循环（核心：监听事件）
    while (1) {
        // 等待事件（阻塞）
        int nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
        if (nfds < 0) {
            perror("epoll_wait失败");
            break;
        }

        // 处理事件
        for (int i = 0; i < nfds; i++) {
            int fd = events[i].data.fd;

            // 1. 新客户端连接
            if (fd == server_fd) {
                struct sockaddr_in client_addr;
                socklen_t client_len = sizeof(client_addr);
                int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
                if (client_fd < 0) {
                    perror("accept失败");
                    continue;
                }
                set_nonblocking(client_fd); // 非阻塞
                // 将客户端fd加入epoll监听
                struct epoll_event ev;
                ev.events = EPOLLIN | EPOLLET;
                ev.data.fd = client_fd;
                epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &ev);
                fprintf(stdout, "[EPoll] 新客户端连接：fd=%d，IP=%s\n",
                        client_fd, inet_ntoa(client_addr.sin_addr));
            }
            // 2. 客户端有数据可读
            else if (events[i].events & EPOLLIN) {
                // 将客户端处理任务加入线程池
                int *client_fd = (int *)malloc(sizeof(int));
                *client_fd = fd;
                thread_pool_add(pool, handle_client, client_fd);
            }
            // 3. 其他事件（错误）
            else {
                fprintf(stderr, "[EPoll] 未知事件：fd=%d，events=%d\n", fd, events[i].events);
                close(fd);
                epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
            }
        }
    }

    // 清理资源
    thread_pool_destroy(pool);
    user_auth_destroy();
    close(server_fd);
    close(epoll_fd);
    return 0;
}