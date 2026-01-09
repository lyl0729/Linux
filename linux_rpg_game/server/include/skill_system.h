#ifndef SKILL_SYSTEM_H
#define SKILL_SYSTEM_H

#include <stdint.h>
#include "game.h"

// 技能学习结构体
typedef struct {
    uint32_t user_id;           // 用户ID
    uint32_t skill_id;          // 技能ID
    uint32_t level;             // 技能等级
    uint32_t experience;        // 技能经验
    time_t last_used;           // 上次使用时间
} UserSkill;

// 技能系统API
void skill_system_init();
void skill_system_destroy();

// 技能学习
int skill_learn(uint32_t user_id, uint32_t skill_id);

// 技能升级
int skill_upgrade(uint32_t user_id, uint32_t skill_id);

// 技能使用
int skill_use(uint32_t user_id, uint32_t target_id, uint32_t skill_id);

// 获取用户技能
UserSkill *skill_get_user_skill(uint32_t user_id, uint32_t skill_id);
UserSkill **skill_get_all_user_skills(uint32_t user_id, int *count);

// 检查技能冷却
int skill_check_cooldown(uint32_t user_id, uint32_t skill_id);

#endif // SKILL_SYSTEM_H
