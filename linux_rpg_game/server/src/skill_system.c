#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include "skill_system.h"
#include "user_manager.h"
#include "game.h"

// 技能系统管理器结构体
typedef struct {
    UserSkill **user_skills;
    uint32_t max_skills;
    uint32_t current_skills;
    pthread_mutex_t lock;
} SkillSystem;

// 全局技能系统
static SkillSystem g_skill_system;

// 初始化技能系统
void skill_system_init()
{
    memset(&g_skill_system, 0, sizeof(g_skill_system));
    g_skill_system.max_skills = 1000;
    g_skill_system.current_skills = 0;
    g_skill_system.user_skills = (UserSkill **)malloc(sizeof(UserSkill *) * g_skill_system.max_skills);
    memset(g_skill_system.user_skills, 0, sizeof(UserSkill *) * g_skill_system.max_skills);
    pthread_mutex_init(&g_skill_system.lock, NULL);

    printf("Skill system initialized\n");
}

// 销毁技能系统
void skill_system_destroy()
{
    pthread_mutex_lock(&g_skill_system.lock);

    for (int i = 0; i < g_skill_system.current_skills; i++) {
        if (g_skill_system.user_skills[i]) {
            free(g_skill_system.user_skills[i]);
        }
    }

    free(g_skill_system.user_skills);
    pthread_mutex_destroy(&g_skill_system.lock);

    printf("Skill system destroyed\n");
}

// 查找用户技能
static UserSkill *find_user_skill(uint32_t user_id, uint32_t skill_id)
{
    for (int i = 0; i < g_skill_system.current_skills; i++) {
        UserSkill *skill = g_skill_system.user_skills[i];
        if (skill->user_id == user_id && skill->skill_id == skill_id) {
            return skill;
        }
    }
    return NULL;
}

// 技能学习
int skill_learn(uint32_t user_id, uint32_t skill_id)
{
    pthread_mutex_lock(&g_skill_system.lock);

    // 检查用户是否已学习该技能
    if (find_user_skill(user_id, skill_id)) {
        pthread_mutex_unlock(&g_skill_system.lock);
        return -1; // 已学习该技能
    }

    // 检查技能系统是否已满
    if (g_skill_system.current_skills >= g_skill_system.max_skills) {
        pthread_mutex_unlock(&g_skill_system.lock);
        return -2; // 技能系统已满
    }

    // 创建新的用户技能
    UserSkill *new_skill = (UserSkill *)malloc(sizeof(UserSkill));
    new_skill->user_id = user_id;
    new_skill->skill_id = skill_id;
    new_skill->level = 1;
    new_skill->experience = 0;
    new_skill->last_used = 0;

    // 添加到技能系统
    g_skill_system.user_skills[g_skill_system.current_skills++] = new_skill;

    pthread_mutex_unlock(&g_skill_system.lock);

    printf("User %d learned skill %d\n", user_id, skill_id);

    return 0;
}

// 技能升级
int skill_upgrade(uint32_t user_id, uint32_t skill_id)
{
    pthread_mutex_lock(&g_skill_system.lock);

    // 查找用户技能
    UserSkill *skill = find_user_skill(user_id, skill_id);
    if (!skill) {
        pthread_mutex_unlock(&g_skill_system.lock);
        return -1; // 未学习该技能
    }

    // 检查是否可以升级
    uint32_t required_exp = skill->level * 50;
    if (skill->experience < required_exp) {
        pthread_mutex_unlock(&g_skill_system.lock);
        return -2; // 经验不足
    }

    // 升级技能
    skill->level++;
    skill->experience = 0;

    pthread_mutex_unlock(&g_skill_system.lock);

    printf("User %d upgraded skill %d to level %d\n", user_id, skill_id, skill->level);

    return skill->level;
}

// 技能使用
int skill_use(uint32_t user_id, uint32_t target_id, uint32_t skill_id)
{
    pthread_mutex_lock(&g_skill_system.lock);

    // 查找用户技能
    UserSkill *skill = find_user_skill(user_id, skill_id);
    if (!skill) {
        pthread_mutex_unlock(&g_skill_system.lock);
        return -1; // 未学习该技能
    }

    // 检查技能冷却
    time_t now = time(NULL);
    Skill *base_skill = get_skill_by_id(skill_id);
    if (base_skill && (now - skill->last_used) < base_skill->cooldown) {
        pthread_mutex_unlock(&g_skill_system.lock);
        return -2; // 技能冷却中
    }

    // 更新技能使用时间和经验
    skill->last_used = now;
    skill->experience += 5;

    pthread_mutex_unlock(&g_skill_system.lock);

    // 检查是否可以升级
    skill_upgrade(user_id, skill_id);

    printf("User %d used skill %d on target %d\n", user_id, skill_id, target_id);

    return 0;
}

// 获取用户技能
UserSkill *skill_get_user_skill(uint32_t user_id, uint32_t skill_id)
{
    pthread_mutex_lock(&g_skill_system.lock);
    UserSkill *skill = find_user_skill(user_id, skill_id);
    pthread_mutex_unlock(&g_skill_system.lock);
    return skill;
}

// 获取用户所有技能
UserSkill **skill_get_all_user_skills(uint32_t user_id, int *count)
{
    pthread_mutex_lock(&g_skill_system.lock);

    // 计算用户技能数量
    *count = 0;
    for (int i = 0; i < g_skill_system.current_skills; i++) {
        if (g_skill_system.user_skills[i]->user_id == user_id) {
            (*count)++;
        }
    }

    // 分配内存并复制技能
    UserSkill **skills = NULL;
    if (*count > 0) {
        skills = (UserSkill **)malloc(sizeof(UserSkill *) * *count);
        int index = 0;
        for (int i = 0; i < g_skill_system.current_skills; i++) {
            if (g_skill_system.user_skills[i]->user_id == user_id) {
                skills[index++] = g_skill_system.user_skills[i];
            }
        }
    }

    pthread_mutex_unlock(&g_skill_system.lock);

    return skills;
}

// 检查技能冷却
int skill_check_cooldown(uint32_t user_id, uint32_t skill_id)
{
    UserSkill *skill = skill_get_user_skill(user_id, skill_id);
    if (!skill) {
        return -1; // 未学习该技能
    }

    Skill *base_skill = get_skill_by_id(skill_id);
    if (!base_skill) {
        return -2; // 技能不存在
    }

    time_t now = time(NULL);
    if ((now - skill->last_used) < base_skill->cooldown) {
        return base_skill->cooldown - (now - skill->last_used); // 返回剩余冷却时间
    }

    return 0; // 技能就绪
}
