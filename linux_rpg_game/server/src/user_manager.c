#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <pthread.h>
#include "user_manager.h"

// 简单的哈希表实现，用于存储用户信息
#define USER_HASH_SIZE 1024

// 哈希表节点
typedef struct UserNode {
    User user;
    struct UserNode *next;
} UserNode;

// 全局用户哈希表
static UserNode *user_hash[USER_HASH_SIZE];
static uint32_t next_user_id = 1;
static pthread_mutex_t user_lock = PTHREAD_MUTEX_INITIALIZER;

// 简单的哈希函数
static uint32_t hash_username(const char *username)
{
    uint32_t hash = 0;
    while (*username) {
        hash = (hash << 5) + hash + *username++;
    }
    return hash % USER_HASH_SIZE;
}

// 简单的密码哈希函数（使用SHA-1简化版，实际项目中应使用更安全的算法）
void hash_password(const char *password, char *hashed_password, int max_len)
{
    uint32_t hash = 5381;
    int c;

    while ((c = *password++)) {
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    }

    // 将哈希值转换为字符串
    snprintf(hashed_password, max_len, "%u", hash);
}

// 验证密码
int verify_password(const char *password, const char *hashed_password)
{
    char temp_hash[MAX_PASSWORD_LEN];
    hash_password(password, temp_hash, sizeof(temp_hash));
    return strcmp(temp_hash, hashed_password) == 0;
}

// 加载用户数据
static void load_users()
{
    FILE *fp = fopen("users.dat", "rb");
    if (!fp) {
        printf("No user data file found, starting with empty user list\n");
        return;
    }

    // 读取下一个用户ID
    fread(&next_user_id, sizeof(next_user_id), 1, fp);
    next_user_id = ntohl(next_user_id);
    printf("Loading users, next_user_id: %d\n", next_user_id);

    // 读取用户数量
    uint32_t user_count;
    fread(&user_count, sizeof(user_count), 1, fp);
    user_count = ntohl(user_count);
    printf("Loading %d users\n", user_count);

    // 读取每个用户
    int i;
    for (i = 0; i < user_count; i++) {
        User user;
        size_t bytes_read = fread(&user, sizeof(User), 1, fp);
        if (bytes_read != 1) {
            printf("Error reading user data\n");
            break;
        }

        // 创建用户节点
        UserNode *new_node = (UserNode *)malloc(sizeof(UserNode));
        if (!new_node) {
            perror("malloc");
            break;
        }
        memcpy(&new_node->user, &user, sizeof(User));
        new_node->next = NULL;

        // 添加到哈希表
        uint32_t hash = hash_username(user.username);
        if (user_hash[hash] == NULL) {
            user_hash[hash] = new_node;
        } else {
            UserNode *current = user_hash[hash];
            while (current->next != NULL) {
                current = current->next;
            }
            current->next = new_node;
        }

        printf("Loaded user: %s\n", user.username);
    }

    fclose(fp);
    printf("User data loaded\n");
}

// 保存用户数据
static void save_users()
{
    FILE *fp = fopen("users.dat", "wb");
    if (!fp) {
        perror("fopen");
        return;
    }

    // 保存下一个用户ID
    uint32_t next_user_id_net = htonl(next_user_id);
    fwrite(&next_user_id_net, sizeof(next_user_id_net), 1, fp);

    // 统计用户数量
    int user_count = 0;
    int i;
    for (i = 0; i < USER_HASH_SIZE; i++) {
        UserNode *node = user_hash[i];
        while (node) {
            user_count++;
            node = node->next;
        }
    }

    // 保存用户数量
    uint32_t user_count_net = htonl(user_count);
    fwrite(&user_count_net, sizeof(user_count_net), 1, fp);
    printf("Saving %d users\n", user_count);

    // 保存每个用户
    for (i = 0; i < USER_HASH_SIZE; i++) {
        UserNode *node = user_hash[i];
        while (node) {
            fwrite(&node->user, sizeof(User), 1, fp);
            printf("Saved user: %s\n", node->user.username);
            node = node->next;
        }
    }

    fclose(fp);
    printf("User data saved\n");
}

// 初始化用户管理器
void user_manager_init()
{
    memset(user_hash, 0, sizeof(user_hash));
    next_user_id = 1;
    
    // 加载用户数据
    load_users();
    
    printf("User manager initialized\n");
}

// 销毁用户管理器
void user_manager_destroy()
{
    // 保存用户数据
    save_users();
    
    int i;
    for (i = 0; i < USER_HASH_SIZE; i++) {
        UserNode *node = user_hash[i];
        while (node) {
            UserNode *temp = node;
            node = node->next;
            free(temp);
        }
        user_hash[i] = NULL;
    }
    printf("User manager destroyed\n");
}

// 根据用户名获取用户
static UserNode *find_user_by_username(const char *username)
{
    uint32_t hash = hash_username(username);
    UserNode *node = user_hash[hash];

    while (node) {
        if (strcmp(node->user.username, username) == 0) {
            return node;
        }
        node = node->next;
    }

    return NULL;
}

// 根据用户ID获取用户
static UserNode *find_user_by_id(uint32_t user_id)
{
    int i;
    for (i = 0; i < USER_HASH_SIZE; i++) {
        UserNode *node = user_hash[i];
        while (node) {
            if (node->user.user_id == user_id) {
                return node;
            }
            node = node->next;
        }
    }
    return NULL;
}

// 用户注册
int user_register(const char *username, const char *password, const char *nickname, RoleType role, User *out_user)
{
    pthread_mutex_lock(&user_lock);

    // 检查用户名是否已存在
    if (find_user_by_username(username) != NULL) {
        pthread_mutex_unlock(&user_lock);
        return -1; // 用户名已存在
    }

    // 创建新用户
    UserNode *new_node = (UserNode *)malloc(sizeof(UserNode));
    if (!new_node) {
        pthread_mutex_unlock(&user_lock);
        return -2; // 内存分配失败
    }

    // 初始化用户信息
    User *user = &new_node->user;
    user->user_id = next_user_id++;
    strcpy(user->username, username);
    hash_password(password, user->password, sizeof(user->password));
    strcpy(user->nickname, nickname);
    user->level = 1;
    user->experience = 0;
    user->room_id = 1; // 默认房间ID

    // 根据角色类型设置初始属性
    switch (role) {
        case ROLE_WARRIOR:
            user->health = 150;
            user->mana = 50;
            user->attack = 20;
            user->defense = 15;
            break;
        case ROLE_MAGE:
            user->health = 80;
            user->mana = 150;
            user->attack = 25;
            user->defense = 8;
            break;
        case ROLE_RANGER:
            user->health = 100;
            user->mana = 100;
            user->attack = 22;
            user->defense = 10;
            break;
        case ROLE_TECHNICIAN:
            user->health = 120;
            user->mana = 120;
            user->attack = 18;
            user->defense = 12;
            break;
        default:
            user->health = 100;
            user->mana = 100;
            user->attack = 15;
            user->defense = 10;
            break;
    }

    user->role = role;

    // 将用户添加到哈希表
    uint32_t hash = hash_username(username);
    new_node->next = user_hash[hash];
    user_hash[hash] = new_node;

    // 设置输出用户信息
    if (out_user) {
        memcpy(out_user, user, sizeof(User));
    }

    pthread_mutex_unlock(&user_lock);
    return 0; // 注册成功
}

// 用户登录
int user_login(const char *username, const char *password, User *out_user)
{
    pthread_mutex_lock(&user_lock);

    // 查找用户
    UserNode *node = find_user_by_username(username);
    if (!node) {
        pthread_mutex_unlock(&user_lock);
        return -1; // 用户不存在
    }

    // 验证密码
    if (!verify_password(password, node->user.password)) {
        pthread_mutex_unlock(&user_lock);
        return -2; // 密码错误
    }

    // 设置输出用户信息
    if (out_user) {
        memcpy(out_user, &node->user, sizeof(User));
    }

    pthread_mutex_unlock(&user_lock);
    return 0; // 登录成功
}

// 根据用户ID获取用户信息
User *get_user_by_id(uint32_t user_id)
{
    pthread_mutex_lock(&user_lock);
    UserNode *node = find_user_by_id(user_id);
    pthread_mutex_unlock(&user_lock);
    return node ? &node->user : NULL;
}

// 根据用户名获取用户信息
User *get_user_by_username(const char *username)
{
    pthread_mutex_lock(&user_lock);
    UserNode *node = find_user_by_username(username);
    pthread_mutex_unlock(&user_lock);
    return node ? &node->user : NULL;
}

// 更新用户信息
int update_user(User *user)
{
    if (!user) {
        return -1;
    }

    pthread_mutex_lock(&user_lock);

    // 查找用户
    UserNode *node = find_user_by_id(user->user_id);
    if (!node) {
        pthread_mutex_unlock(&user_lock);
        return -2; // 用户不存在
    }

    // 更新用户信息（不更新密码）
    char password[MAX_PASSWORD_LEN];
    strcpy(password, node->user.password); // 保存原密码
    memcpy(&node->user, user, sizeof(User));
    strcpy(node->user.password, password); // 恢复原密码

    pthread_mutex_unlock(&user_lock);
    return 0; // 更新成功
}
