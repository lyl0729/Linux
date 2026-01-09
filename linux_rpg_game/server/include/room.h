#ifndef ROOM_H
#define ROOM_H

#include <stdint.h>
#include "game.h"

// 房间结构体
typedef struct {
    uint32_t room_id;           // 房间ID
    char name[MAX_ROOM_NAME_LEN];
    RoomType type;              // 房间类型
    uint32_t max_players;       // 最大玩家数
    uint32_t current_players;   // 当前玩家数
    uint32_t map_id;            // 房间关联的地图ID
    uint32_t *player_ids;       // 房间内的玩家ID列表
    pthread_mutex_t lock;       // 房间锁
} Room;

// 房间管理器API
void room_manager_init();
void room_manager_destroy();

// 房间操作
Room *room_create(const char *name, RoomType type, uint32_t max_players, uint32_t map_id);
int room_destroy(uint32_t room_id);
Room *room_get_by_id(uint32_t room_id);
Room *room_get_by_name(const char *name);

// 玩家操作
int room_add_player(uint32_t room_id, uint32_t player_id);
int room_remove_player(uint32_t room_id, uint32_t player_id);
int room_get_player_count(uint32_t room_id);
uint32_t *room_get_players(uint32_t room_id, int *count);

// 房间列表
Room **room_get_all(int *count);

// 房间聊天
int room_broadcast_message(uint32_t room_id, const char *sender, const char *message);

#endif // ROOM_H
