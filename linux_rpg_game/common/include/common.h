#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>

// 定义常量
#define MAX_BUFFER_SIZE 4096
#define MAX_USERNAME_LEN 32
#define MAX_PASSWORD_LEN 32
#define MAX_NICKNAME_LEN 32
#define MAX_ROOM_NAME_LEN 32
#define MAX_ITEM_NAME_LEN 32
#define MAX_SKILL_NAME_LEN 32
#define MAX_MAP_NAME_LEN 32

// 消息类型定义
typedef enum {
    MSG_LOGIN_REQUEST = 1,
    MSG_LOGIN_RESPONSE,
    MSG_REGISTER_REQUEST,
    MSG_REGISTER_RESPONSE,
    MSG_CHAT,
    MSG_GAME_COMMAND,
    MSG_GAME_RESPONSE,
    MSG_SYSTEM_BROADCAST,
    MSG_ROOM_CHANGE,
    MSG_COMBAT_ACTION,
    MSG_COMBAT_RESULT,
    MSG_ITEM_ACTION,
    MSG_SKILL_ACTION,
    MSG_QUEST_ACTION,
    MSG_QUEST_UPDATE,
    MSG_CHARACTER_INFO,
    MSG_MAP_INFO,
    MSG_ERROR
} MessageType;

// 基础消息结构体
typedef struct {
    uint32_t type;       // 消息类型
    uint32_t length;     // 消息长度
    uint8_t data[];      // 消息数据
} Message;

// 登录请求
typedef struct {
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN];
} LoginRequest;

// 登录响应
typedef struct {
    uint32_t success;    // 1表示成功，0表示失败
    char message[128];   // 响应消息
    uint32_t user_id;    // 用户ID
} LoginResponse;

// 注册请求
typedef struct {
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN];
    char nickname[MAX_NICKNAME_LEN];
} RegisterRequest;

// 注册响应
typedef struct {
    uint32_t success;    // 1表示成功，0表示失败
    char message[128];   // 响应消息
} RegisterResponse;

// 聊天消息
typedef struct {
    uint32_t sender_id;  // 发送者ID
    char sender_name[MAX_NICKNAME_LEN];
    char content[512];   // 聊天内容
} ChatMessage;

// 游戏命令
typedef struct {
    uint32_t user_id;    // 用户ID
    char command[128];   // 命令内容
} GameCommand;

// 游戏响应
typedef struct {
    uint32_t user_id;    // 用户ID
    uint32_t success;    // 1表示成功，0表示失败
    char message[256];   // 响应消息
} GameResponse;

// 错误消息
typedef struct {
    uint32_t code;       // 错误码
    char message[128];   // 错误描述
} ErrorMessage;

// 角色类型
typedef enum {
    ROLE_WARRIOR = 1,
    ROLE_MAGE,
    ROLE_RANGER,
    ROLE_TECHNICIAN
} RoleType;

// 物品类型
typedef enum {
    ITEM_WEAPON = 1,
    ITEM_ARMOR,
    ITEM_CONSUMABLE,
    ITEM_QUEST,
    ITEM_MATERIAL
} ItemType;

// 房间类型
typedef enum {
    ROOM_WORLD_MAP = 1,
    ROOM_COMBAT,
    ROOM_SAFE_ZONE,
    ROOM_GUILD,
    ROOM_MARKET
} RoomType;

#endif // COMMON_H
