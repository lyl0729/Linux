#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define MAX_ROOM 10          // 最大房间数
#define MAX_PLAYER_PER_ROOM 4 // 每个房间最大玩家数

// 玩家结构体
typedef struct {
    int fd;             // 客户端fd
    char username[32];  // 用户名
    int ready;          // 是否准备：0=未准备 1=准备
} Player;

// 房间结构体
typedef struct {
    int room_id;                // 房间ID
    Player players[MAX_PLAYER_PER_ROOM]; // 玩家列表
    int player_count;           // 当前玩家数
    pthread_mutex_t room_lock;  // 房间锁（并发安全）
} Room;

// 房间管理器
typedef struct {
    Room rooms[MAX_ROOM];       // 房间数组
    int room_count;             // 当前房间数
    pthread_mutex_t manager_lock; // 管理器锁
} RoomManager;

// 全局房间管理器
RoomManager *g_manager = NULL;

// 初始化房间管理器
RoomManager *room_manager_init() {
    g_manager = (RoomManager *)malloc(sizeof(RoomManager));
    memset(g_manager, 0, sizeof(RoomManager));
    pthread_mutex_init(&g_manager->manager_lock, NULL);

    // 初始化1个默认房间
    g_manager->rooms[0].room_id = 1001;
    g_manager->rooms[0].player_count = 0;
    pthread_mutex_init(&g_manager->rooms[0].room_lock, NULL);
    g_manager->room_count = 1;

    printf("[房间管理器] 初始化完成，默认房间ID=1001\n");
    return g_manager;
}

// 创建新房间
int create_room() {
    if (g_manager->room_count >= MAX_ROOM) {
        fprintf(stderr, "[房间管理器] 错误：房间数已达上限！\n");
        return -1;
    }

    pthread_mutex_lock(&g_manager->manager_lock);
    // 生成房间ID（1001,1002...）
    int new_room_id = 1001 + g_manager->room_count;
    Room *new_room = &g_manager->rooms[g_manager->room_count];
    new_room->room_id = new_room_id;
    new_room->player_count = 0;
    pthread_mutex_init(&new_room->room_lock, NULL);
    g_manager->room_count++;
    pthread_mutex_unlock(&g_manager->manager_lock);

    printf("[房间管理器] 成功创建房间：ID=%d\n", new_room_id);
    return new_room_id;
}

// 加入房间
int join_room(int room_id, int client_fd, const char *username) {
    pthread_mutex_lock(&g_manager->manager_lock);
    // 查找房间
    Room *target_room = NULL;
    for (int i = 0; i < g_manager->room_count; i++) {
        if (g_manager->rooms[i].room_id == room_id) {
            target_room = &g_manager->rooms[i];
            break;
        }
    }
    if (target_room == NULL) {
        pthread_mutex_unlock(&g_manager->manager_lock);
        fprintf(stderr, "[房间管理器] 错误：房间%d不存在！\n", room_id);
        return -1;
    }

    // 检查房间是否满员
    pthread_mutex_lock(&target_room->room_lock);
    if (target_room->player_count >= MAX_PLAYER_PER_ROOM) {
        pthread_mutex_unlock(&target_room->room_lock);
        pthread_mutex_unlock(&g_manager->manager_lock);
        fprintf(stderr, "[房间管理器] 错误：房间%d已满！\n", room_id);
        return -1;
    }

    // 添加玩家
    Player *player = &target_room->players[target_room->player_count];
    player->fd = client_fd;
    strcpy(player->username, username);
    player->ready = 0;
    target_room->player_count++;

    printf("[房间管理器] 玩家%s加入房间%d，当前人数=%d\n",
            username, room_id, target_room->player_count);

    pthread_mutex_unlock(&target_room->room_lock);
    pthread_mutex_unlock(&g_manager->manager_lock);
    return 0;
}

// 玩家准备
int player_ready(int room_id, int client_fd) {
    // 查找房间和玩家（省略，逻辑同join_room）
    // 标记player->ready = 1
    // 检查所有玩家是否准备，准备完成则开始游戏
    return 0;
}

// 销毁房间管理器
void room_manager_destroy() {
    if (g_manager == NULL) return;

    pthread_mutex_lock(&g_manager->manager_lock);
    for (int i = 0; i < g_manager->room_count; i++) {
        pthread_mutex_destroy(&g_manager->rooms[i].room_lock);
    }
    pthread_mutex_unlock(&g_manager->manager_lock);

    pthread_mutex_destroy(&g_manager->manager_lock);
    free(g_manager);
    printf("[房间管理器] 销毁完成\n");
}