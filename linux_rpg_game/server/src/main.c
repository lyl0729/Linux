#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include "server.h"
#include "user_manager.h"
#include "game.h"
#include "persistence.h"
#include "room.h"

Server *g_server = NULL;

// 信号处理函数
void handle_signal(int sig)
{
    printf("Received signal %d, shutting down server...\n", sig);
    if (g_server) {
        server_stop(g_server);
        server_destroy(g_server);
        g_server = NULL;
    }
    game_destroy();
    room_manager_destroy();
    persistence_destroy();
    user_manager_destroy();
    exit(0);
}

int main(int argc, char *argv[])
{
    int port = 8888;
    int max_clients = 100;
    int thread_count = 4;
    int queue_size = 100;

    // 解析命令行参数
    if (argc > 1) {
        port = atoi(argv[1]);
    }

    // 注册信号处理函数
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    // 初始化用户管理器
    user_manager_init();

    // 初始化持久化系统
    if (persistence_init("../data") < 0) {
        fprintf(stderr, "Failed to initialize persistence\n");
        user_manager_destroy();
        return 1;
    }

    // 初始化游戏系统
    game_init();

    // 初始化房间管理器
    room_manager_init();

    // 加载所有数据
    load_all_data();

    // 创建服务器
    g_server = server_create(port, max_clients, thread_count, queue_size);
    if (!g_server) {
        fprintf(stderr, "Failed to create server\n");
        game_destroy();
        room_manager_destroy();
        persistence_destroy();
        user_manager_destroy();
        return 1;
    }

    // 启动服务器
    printf("Server starting on port %d...\n", port);
    if (server_start(g_server) < 0) {
        fprintf(stderr, "Failed to start server\n");
        server_destroy(g_server);
        user_manager_destroy();
        return 1;
    }

    // 销毁服务器和用户管理器
    server_destroy(g_server);
    user_manager_destroy();

    return 0;
}
