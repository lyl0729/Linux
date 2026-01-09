#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "room.h"
#include "user_manager.h"
#include "server.h"

// 房间管理器结构体
typedef struct {
    Room **rooms;
    uint32_t max_rooms;
    uint32_t current_rooms;
    uint32_t next_room_id;
    pthread_mutex_t lock;
} RoomManager;

// 全局房间管理器
static RoomManager g_room_manager;

// 初始化房间管理器
void room_manager_init()
{
    memset(&g_room_manager, 0, sizeof(g_room_manager));
    g_room_manager.max_rooms = 100;
    g_room_manager.current_rooms = 0;
    g_room_manager.next_room_id = 1;
    g_room_manager.rooms = (Room **)malloc(sizeof(Room *) * g_room_manager.max_rooms);
    memset(g_room_manager.rooms, 0, sizeof(Room *) * g_room_manager.max_rooms);
    pthread_mutex_init(&g_room_manager.lock, NULL);

    // 创建默认房间
    room_create("Starter Room", ROOM_SAFE_ZONE, 50, 1);
    room_create("Combat Zone", ROOM_COMBAT, 30, 2);
    room_create("Market", ROOM_MARKET, 20, 3);
    room_create("Guild Hall", ROOM_GUILD, 40, 4);

    printf("Room manager initialized\n");
}

// 销毁房间管理器
void room_manager_destroy()
{
    pthread_mutex_lock(&g_room_manager.lock);

    // 销毁所有房间
    for (uint32_t i = 0; i < g_room_manager.current_rooms; i++) {
        if (g_room_manager.rooms[i]) {
            if (g_room_manager.rooms[i]->player_ids) {
                free(g_room_manager.rooms[i]->player_ids);
            }
            pthread_mutex_destroy(&g_room_manager.rooms[i]->lock);
            free(g_room_manager.rooms[i]);
        }
    }

    free(g_room_manager.rooms);
    pthread_mutex_destroy(&g_room_manager.lock);

    printf("Room manager destroyed\n");
}

// 创建房间
Room *room_create(const char *name, RoomType type, uint32_t max_players, uint32_t map_id)
{
    pthread_mutex_lock(&g_room_manager.lock);

    // 检查房间数量是否超过上限
    if (g_room_manager.current_rooms >= g_room_manager.max_rooms) {
        pthread_mutex_unlock(&g_room_manager.lock);
        return NULL;
    }

    // 创建房间
    Room *room = (Room *)malloc(sizeof(Room));
    if (!room) {
        pthread_mutex_unlock(&g_room_manager.lock);
        return NULL;
    }

    // 初始化房间
    room->room_id = g_room_manager.next_room_id++;
    strcpy(room->name, name);
    room->type = type;
    room->max_players = max_players;
    room->current_players = 0;
    room->map_id = map_id;
    room->player_ids = (uint32_t *)malloc(sizeof(uint32_t) * max_players);
    memset(room->player_ids, 0, sizeof(uint32_t) * max_players);
    pthread_mutex_init(&room->lock, NULL);

    // 添加到房间列表
    g_room_manager.rooms[g_room_manager.current_rooms++] = room;

    pthread_mutex_unlock(&g_room_manager.lock);

    printf("Room created: %s (ID: %d, Type: %d, Max Players: %d, Map: %d)\n",
           name, room->room_id, type, max_players, map_id);

    return room;
}

// 销毁房间
int room_destroy(uint32_t room_id)
{
    pthread_mutex_lock(&g_room_manager.lock);

    // 查找房间
    int room_index = -1;
    for (uint32_t i = 0; i < g_room_manager.current_rooms; i++) {
        if (g_room_manager.rooms[i]->room_id == room_id) {
            room_index = i;
            break;
        }
    }

    if (room_index == -1) {
        pthread_mutex_unlock(&g_room_manager.lock);
        return -1;
    }

    // 销毁房间
    Room *room = g_room_manager.rooms[room_index];
    pthread_mutex_lock(&room->lock);

    // 移除所有玩家
    for (uint32_t i = 0; i < room->current_players; i++) {
        // 实际项目中应通知玩家房间已销毁
    }

    pthread_mutex_unlock(&room->lock);

    // 释放资源
    free(room->player_ids);
    pthread_mutex_destroy(&room->lock);
    free(room);

    // 从列表中移除
    for (uint32_t i = room_index; i < g_room_manager.current_rooms - 1; i++) {
        g_room_manager.rooms[i] = g_room_manager.rooms[i + 1];
    }
    g_room_manager.current_rooms--;

    pthread_mutex_unlock(&g_room_manager.lock);

    printf("Room destroyed: ID %d\n", room_id);

    return 0;
}

// 根据ID获取房间
Room *room_get_by_id(uint32_t room_id)
{
    pthread_mutex_lock(&g_room_manager.lock);

    for (uint32_t i = 0; i < g_room_manager.current_rooms; i++) {
        if (g_room_manager.rooms[i]->room_id == room_id) {
            pthread_mutex_unlock(&g_room_manager.lock);
            return g_room_manager.rooms[i];
        }
    }

    pthread_mutex_unlock(&g_room_manager.lock);
    return NULL;
}

// 根据名称获取房间
Room *room_get_by_name(const char *name)
{
    pthread_mutex_lock(&g_room_manager.lock);

    for (uint32_t i = 0; i < g_room_manager.current_rooms; i++) {
        if (strcmp(g_room_manager.rooms[i]->name, name) == 0) {
            pthread_mutex_unlock(&g_room_manager.lock);
            return g_room_manager.rooms[i];
        }
    }

    pthread_mutex_unlock(&g_room_manager.lock);
    return NULL;
}

// 添加玩家到房间
int room_add_player(uint32_t room_id, uint32_t player_id)
{
    // 获取房间
    Room *room = room_get_by_id(room_id);
    if (!room) {
        return -1;
    }

    pthread_mutex_lock(&room->lock);

    // 检查房间是否已满
    if (room->current_players >= room->max_players) {
        pthread_mutex_unlock(&room->lock);
        return -2;
    }

    // 检查玩家是否已在房间中
    for (uint32_t i = 0; i < room->current_players; i++) {
        if (room->player_ids[i] == player_id) {
            pthread_mutex_unlock(&room->lock);
            return -3;
        }
    }

    // 添加玩家
    room->player_ids[room->current_players++] = player_id;

    pthread_mutex_unlock(&room->lock);

    // 更新玩家的房间ID
    User *user = get_user_by_id(player_id);
    if (user) {
        user->room_id = room_id;
    }

    printf("Player %d added to room %d (%s)\n", player_id, room_id, room->name);

    return 0;
}

// 从房间中移除玩家
int room_remove_player(uint32_t room_id, uint32_t player_id)
{
    // 获取房间
    Room *room = room_get_by_id(room_id);
    if (!room) {
        return -1;
    }

    pthread_mutex_lock(&room->lock);

    // 查找玩家
    int player_index = -1;
    for (uint32_t i = 0; i < room->current_players; i++) {
        if (room->player_ids[i] == player_id) {
            player_index = i;
            break;
        }
    }

    if (player_index == -1) {
        pthread_mutex_unlock(&room->lock);
        return -2;
    }

    // 移除玩家
    for (uint32_t i = player_index; i < room->current_players - 1; i++) {
        room->player_ids[i] = room->player_ids[i + 1];
    }
    room->current_players--;

    pthread_mutex_unlock(&room->lock);

    // 更新玩家的房间ID
    User *user = get_user_by_id(player_id);
    if (user) {
        user->room_id = 0;
    }

    printf("Player %d removed from room %d (%s)\n", player_id, room_id, room->name);

    return 0;
}

// 获取房间玩家数量
int room_get_player_count(uint32_t room_id)
{
    Room *room = room_get_by_id(room_id);
    if (!room) {
        return -1;
    }

    pthread_mutex_lock(&room->lock);
    int count = room->current_players;
    pthread_mutex_unlock(&room->lock);

    return count;
}

// 获取房间内的玩家列表
uint32_t *room_get_players(uint32_t room_id, int *count)
{
    Room *room = room_get_by_id(room_id);
    if (!room) {
        *count = 0;
        return NULL;
    }

    pthread_mutex_lock(&room->lock);
    *count = room->current_players;
    uint32_t *players = (uint32_t *)malloc(sizeof(uint32_t) * *count);
    memcpy(players, room->player_ids, sizeof(uint32_t) * *count);
    pthread_mutex_unlock(&room->lock);

    return players;
}

// 获取所有房间
Room **room_get_all(int *count)
{
    pthread_mutex_lock(&g_room_manager.lock);
    *count = g_room_manager.current_rooms;
    Room **rooms = (Room **)malloc(sizeof(Room *) * *count);
    memcpy(rooms, g_room_manager.rooms, sizeof(Room *) * *count);
    pthread_mutex_unlock(&g_room_manager.lock);

    return rooms;
}

// 房间内广播消息
int room_broadcast_message(uint32_t room_id, const char *sender, const char *message)
{
    // 简化实现，实际项目中应实现完整的房间广播功能
    printf("Room %d broadcast from %s: %s\n", room_id, sender, message);
    return 0;
}
