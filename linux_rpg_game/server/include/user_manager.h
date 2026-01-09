#ifndef USER_MANAGER_H
#define USER_MANAGER_H

#include <stdint.h>
#include <pthread.h>
#include "common.h"

// 用户结构体
typedef struct {
    uint32_t user_id;           // 用户ID
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN]; // 加密后的密码
    char nickname[MAX_NICKNAME_LEN];
    uint32_t level;             // 角色等级
    uint32_t experience;        // 经验值
    uint32_t health;            // 生命值
    uint32_t mana;              // 魔法值
    uint32_t attack;            // 攻击力
    uint32_t defense;           // 防御力
    RoleType role;              // 角色类型
    uint32_t room_id;           // 当前房间ID
} User;

// 用户管理器API
void user_manager_init();
void user_manager_destroy();

// 用户注册
int user_register(const char *username, const char *password, const char *nickname, RoleType role, User *out_user);

// 用户登录
int user_login(const char *username, const char *password, User *out_user);

// 根据用户ID获取用户信息
User *get_user_by_id(uint32_t user_id);

// 根据用户名获取用户信息
User *get_user_by_username(const char *username);

// 更新用户信息
int update_user(User *user);

// 密码加密
void hash_password(const char *password, char *hashed_password, int max_len);

// 验证密码
int verify_password(const char *password, const char *hashed_password);

#endif // USER_MANAGER_H
