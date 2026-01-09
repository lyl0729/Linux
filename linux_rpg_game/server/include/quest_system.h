#ifndef QUEST_SYSTEM_H
#define QUEST_SYSTEM_H

#include <stdint.h>
#include <time.h>

// 任务状态
typedef enum {
    QUEST_STATUS_AVAILABLE,
    QUEST_STATUS_ACCEPTED,
    QUEST_STATUS_IN_PROGRESS,
    QUEST_STATUS_COMPLETED,
    QUEST_STATUS_REWARDED
} QuestStatus;

// 任务结构体
typedef struct {
    uint32_t quest_id;          // 任务ID
    char name[64];             // 任务名称
    char description[256];      // 任务描述
    uint32_t required_level;    // 需求等级
    uint32_t experience_reward; // 经验奖励
    uint32_t gold_reward;       // 金币奖励
    uint32_t item_reward;       // 物品奖励
    uint32_t monster_kills;     // 需要杀死的怪物数量
    uint32_t item_collect;      // 需要收集的物品数量
} Quest;

// 用户任务结构体
typedef struct {
    uint32_t user_id;           // 用户ID
    uint32_t quest_id;          // 任务ID
    QuestStatus status;         // 任务状态
    uint32_t monster_kills;     // 当前杀死的怪物数量
    uint32_t item_collect;      // 当前收集的物品数量
    time_t accepted_time;       // 接受时间
    time_t completed_time;      // 完成时间
} UserQuest;

// 任务系统API
void quest_system_init();
void quest_system_destroy();

// 任务管理
Quest *quest_create(const char *name, const char *description, uint32_t required_level, uint32_t exp_reward, uint32_t gold_reward, uint32_t item_reward, uint32_t monster_kills, uint32_t item_collect);
int quest_destroy(uint32_t quest_id);
Quest *quest_get_by_id(uint32_t quest_id);

// 用户任务
int quest_accept(uint32_t user_id, uint32_t quest_id);
int quest_progress(uint32_t user_id, uint32_t quest_id, uint32_t monster_kills, uint32_t item_collect);
int quest_complete(uint32_t user_id, uint32_t quest_id);
int quest_reward(uint32_t user_id, uint32_t quest_id);

// 获取用户任务
UserQuest *quest_get_user_quest(uint32_t user_id, uint32_t quest_id);
UserQuest **quest_get_all_user_quests(uint32_t user_id, int *count);

// 获取可用任务
Quest **quest_get_available_quests(uint32_t user_id, int *count);

#endif // QUEST_SYSTEM_H
