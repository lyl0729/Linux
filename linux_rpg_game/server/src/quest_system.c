#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include "quest_system.h"
#include "user_manager.h"
#include "game.h"

// 任务系统管理器结构体
typedef struct {
    Quest **quests;
    UserQuest **user_quests;
    uint32_t max_quests;
    uint32_t current_quests;
    uint32_t max_user_quests;
    uint32_t current_user_quests;
    uint32_t next_quest_id;
    pthread_mutex_t lock;
} QuestSystem;

// 全局任务系统
static QuestSystem g_quest_system;

// 初始化任务系统
void quest_system_init()
{
    memset(&g_quest_system, 0, sizeof(g_quest_system));
    g_quest_system.max_quests = 100;
    g_quest_system.current_quests = 0;
    g_quest_system.max_user_quests = 1000;
    g_quest_system.current_user_quests = 0;
    g_quest_system.next_quest_id = 1;
    g_quest_system.quests = (Quest **)malloc(sizeof(Quest *) * g_quest_system.max_quests);
    g_quest_system.user_quests = (UserQuest **)malloc(sizeof(UserQuest *) * g_quest_system.max_user_quests);
    memset(g_quest_system.quests, 0, sizeof(Quest *) * g_quest_system.max_quests);
    memset(g_quest_system.user_quests, 0, sizeof(UserQuest *) * g_quest_system.max_user_quests);
    pthread_mutex_init(&g_quest_system.lock, NULL);

    // 创建默认任务
    quest_create("First Kill", "Kill 5 monsters to prove your strength", 1, 100, 50, 1, 5, 0);
    quest_create("Item Collection", "Collect 10 items from monsters", 2, 150, 75, 2, 0, 10);
    quest_create("Level Up", "Reach level 5", 3, 200, 100, 3, 0, 0);

    printf("Quest system initialized\n");
}

// 销毁任务系统
void quest_system_destroy()
{
    pthread_mutex_lock(&g_quest_system.lock);

    // 销毁所有任务
    for (int i = 0; i < g_quest_system.current_quests; i++) {
        if (g_quest_system.quests[i]) {
            free(g_quest_system.quests[i]);
        }
    }

    // 销毁所有用户任务
    for (int i = 0; i < g_quest_system.current_user_quests; i++) {
        if (g_quest_system.user_quests[i]) {
            free(g_quest_system.user_quests[i]);
        }
    }

    free(g_quest_system.quests);
    free(g_quest_system.user_quests);
    pthread_mutex_destroy(&g_quest_system.lock);

    printf("Quest system destroyed\n");
}

// 查找任务
static Quest *find_quest(uint32_t quest_id)
{
    for (int i = 0; i < g_quest_system.current_quests; i++) {
        if (g_quest_system.quests[i]->quest_id == quest_id) {
            return g_quest_system.quests[i];
        }
    }
    return NULL;
}

// 查找用户任务
static UserQuest *find_user_quest(uint32_t user_id, uint32_t quest_id)
{
    for (int i = 0; i < g_quest_system.current_user_quests; i++) {
        UserQuest *uq = g_quest_system.user_quests[i];
        if (uq->user_id == user_id && uq->quest_id == quest_id) {
            return uq;
        }
    }
    return NULL;
}

// 创建任务
Quest *quest_create(const char *name, const char *description, uint32_t required_level, uint32_t exp_reward, uint32_t gold_reward, uint32_t item_reward, uint32_t monster_kills, uint32_t item_collect)
{
    pthread_mutex_lock(&g_quest_system.lock);

    // 检查任务数量是否超过上限
    if (g_quest_system.current_quests >= g_quest_system.max_quests) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return NULL;
    }

    // 创建新任务
    Quest *quest = (Quest *)malloc(sizeof(Quest));
    quest->quest_id = g_quest_system.next_quest_id++;
    strcpy(quest->name, name);
    strcpy(quest->description, description);
    quest->required_level = required_level;
    quest->experience_reward = exp_reward;
    quest->gold_reward = gold_reward;
    quest->item_reward = item_reward;
    quest->monster_kills = monster_kills;
    quest->item_collect = item_collect;

    // 添加到任务列表
    g_quest_system.quests[g_quest_system.current_quests++] = quest;

    pthread_mutex_unlock(&g_quest_system.lock);

    printf("Quest created: %s (ID: %d)\n", name, quest->quest_id);

    return quest;
}

// 销毁任务
int quest_destroy(uint32_t quest_id)
{
    pthread_mutex_lock(&g_quest_system.lock);

    // 查找任务
    int quest_index = -1;
    for (int i = 0; i < g_quest_system.current_quests; i++) {
        if (g_quest_system.quests[i]->quest_id == quest_id) {
            quest_index = i;
            break;
        }
    }

    if (quest_index == -1) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -1;
    }

    // 销毁任务
    free(g_quest_system.quests[quest_index]);

    // 从列表中移除
    for (int i = quest_index; i < g_quest_system.current_quests - 1; i++) {
        g_quest_system.quests[i] = g_quest_system.quests[i + 1];
    }
    g_quest_system.current_quests--;

    pthread_mutex_unlock(&g_quest_system.lock);

    printf("Quest destroyed: ID %d\n", quest_id);

    return 0;
}

// 根据ID获取任务
Quest *quest_get_by_id(uint32_t quest_id)
{
    pthread_mutex_lock(&g_quest_system.lock);
    Quest *quest = find_quest(quest_id);
    pthread_mutex_unlock(&g_quest_system.lock);
    return quest;
}

// 接受任务
int quest_accept(uint32_t user_id, uint32_t quest_id)
{
    pthread_mutex_lock(&g_quest_system.lock);

    // 检查用户是否已接受该任务
    if (find_user_quest(user_id, quest_id)) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -1; // 已接受该任务
    }

    // 检查用户等级是否满足要求
    User *user = get_user_by_id(user_id);
    if (!user) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -2; // 用户不存在
    }

    Quest *quest = find_quest(quest_id);
    if (!quest) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -3; // 任务不存在
    }

    if (user->level < quest->required_level) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -4; // 等级不足
    }

    // 检查用户任务数量是否超过上限
    if (g_quest_system.current_user_quests >= g_quest_system.max_user_quests) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -5; // 用户任务数量已满
    }

    // 创建用户任务
    UserQuest *user_quest = (UserQuest *)malloc(sizeof(UserQuest));
    user_quest->user_id = user_id;
    user_quest->quest_id = quest_id;
    user_quest->status = QUEST_STATUS_ACCEPTED;
    user_quest->monster_kills = 0;
    user_quest->item_collect = 0;
    user_quest->accepted_time = time(NULL);
    user_quest->completed_time = 0;

    // 添加到用户任务列表
    g_quest_system.user_quests[g_quest_system.current_user_quests++] = user_quest;

    pthread_mutex_unlock(&g_quest_system.lock);

    printf("User %d accepted quest %d (%s)\n", user_id, quest_id, quest->name);

    return 0;
}

// 更新任务进度
int quest_progress(uint32_t user_id, uint32_t quest_id, uint32_t monster_kills, uint32_t item_collect)
{
    pthread_mutex_lock(&g_quest_system.lock);

    // 查找用户任务
    UserQuest *user_quest = find_user_quest(user_id, quest_id);
    if (!user_quest) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -1; // 用户未接受该任务
    }

    // 查找任务
    Quest *quest = find_quest(quest_id);
    if (!quest) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -2; // 任务不存在
    }

    // 更新进度
    user_quest->monster_kills += monster_kills;
    if (user_quest->monster_kills > quest->monster_kills) {
        user_quest->monster_kills = quest->monster_kills;
    }

    user_quest->item_collect += item_collect;
    if (user_quest->item_collect > quest->item_collect) {
        user_quest->item_collect = quest->item_collect;
    }

    // 检查是否完成任务
    if (user_quest->monster_kills >= quest->monster_kills && user_quest->item_collect >= quest->item_collect) {
        user_quest->status = QUEST_STATUS_COMPLETED;
        user_quest->completed_time = time(NULL);
    } else {
        user_quest->status = QUEST_STATUS_IN_PROGRESS;
    }

    pthread_mutex_unlock(&g_quest_system.lock);

    printf("User %d progressed quest %d: Monsters=%d/%d, Items=%d/%d\n", 
           user_id, quest_id, user_quest->monster_kills, quest->monster_kills, 
           user_quest->item_collect, quest->item_collect);

    return 0;
}

// 完成任务
int quest_complete(uint32_t user_id, uint32_t quest_id)
{
    pthread_mutex_lock(&g_quest_system.lock);

    // 查找用户任务
    UserQuest *user_quest = find_user_quest(user_id, quest_id);
    if (!user_quest) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -1; // 用户未接受该任务
    }

    // 查找任务
    Quest *quest = find_quest(quest_id);
    if (!quest) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -2; // 任务不存在
    }

    // 检查任务是否已完成
    if (user_quest->status != QUEST_STATUS_COMPLETED) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -3; // 任务未完成
    }

    pthread_mutex_unlock(&g_quest_system.lock);

    printf("User %d completed quest %d (%s)\n", user_id, quest_id, quest->name);

    return 0;
}

// 领取任务奖励
int quest_reward(uint32_t user_id, uint32_t quest_id)
{
    pthread_mutex_lock(&g_quest_system.lock);

    // 查找用户任务
    UserQuest *user_quest = find_user_quest(user_id, quest_id);
    if (!user_quest) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -1; // 用户未接受该任务
    }

    // 查找任务
    Quest *quest = find_quest(quest_id);
    if (!quest) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -2; // 任务不存在
    }

    // 检查任务是否已完成
    if (user_quest->status != QUEST_STATUS_COMPLETED) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -3; // 任务未完成
    }

    // 检查任务是否已领取奖励
    if (user_quest->status == QUEST_STATUS_REWARDED) {
        pthread_mutex_unlock(&g_quest_system.lock);
        return -4; // 奖励已领取
    }

    // 更新任务状态
    user_quest->status = QUEST_STATUS_REWARDED;

    pthread_mutex_unlock(&g_quest_system.lock);

    // 给予奖励
    User *user = get_user_by_id(user_id);
    if (user) {
        // 添加经验
        experience_add(user_id, quest->experience_reward);
        // 添加金币（简化实现）
        // 添加物品（简化实现）
    }

    printf("User %d received reward for quest %d: %d exp, %d gold\n", 
           user_id, quest_id, quest->experience_reward, quest->gold_reward);

    return 0;
}

// 获取用户任务
UserQuest *quest_get_user_quest(uint32_t user_id, uint32_t quest_id)
{
    pthread_mutex_lock(&g_quest_system.lock);
    UserQuest *user_quest = find_user_quest(user_id, quest_id);
    pthread_mutex_unlock(&g_quest_system.lock);
    return user_quest;
}

// 获取用户所有任务
UserQuest **quest_get_all_user_quests(uint32_t user_id, int *count)
{
    pthread_mutex_lock(&g_quest_system.lock);

    // 计算用户任务数量
    *count = 0;
    for (int i = 0; i < g_quest_system.current_user_quests; i++) {
        if (g_quest_system.user_quests[i]->user_id == user_id) {
            (*count)++;
        }
    }

    // 分配内存并复制任务
    UserQuest **user_quests = NULL;
    if (*count > 0) {
        user_quests = (UserQuest **)malloc(sizeof(UserQuest *) * *count);
        int index = 0;
        for (int i = 0; i < g_quest_system.current_user_quests; i++) {
            if (g_quest_system.user_quests[i]->user_id == user_id) {
                user_quests[index++] = g_quest_system.user_quests[i];
            }
        }
    }

    pthread_mutex_unlock(&g_quest_system.lock);

    return user_quests;
}

// 获取可用任务
Quest **quest_get_available_quests(uint32_t user_id, int *count)
{
    pthread_mutex_lock(&g_quest_system.lock);

    // 获取用户信息
    User *user = get_user_by_id(user_id);
    if (!user) {
        *count = 0;
        pthread_mutex_unlock(&g_quest_system.lock);
        return NULL;
    }

    // 计算可用任务数量
    *count = 0;
    for (int i = 0; i < g_quest_system.current_quests; i++) {
        Quest *quest = g_quest_system.quests[i];
        // 检查等级要求
        if (user->level < quest->required_level) {
            continue;
        }
        // 检查是否已接受
        if (find_user_quest(user_id, quest->quest_id)) {
            continue;
        }
        (*count)++;
    }

    // 分配内存并复制任务
    Quest **available_quests = NULL;
    if (*count > 0) {
        available_quests = (Quest **)malloc(sizeof(Quest *) * *count);
        int index = 0;
        for (int i = 0; i < g_quest_system.current_quests; i++) {
            Quest *quest = g_quest_system.quests[i];
            if (user->level >= quest->required_level && !find_user_quest(user_id, quest->quest_id)) {
                available_quests[index++] = quest;
            }
        }
    }

    pthread_mutex_unlock(&g_quest_system.lock);

    return available_quests;
}
