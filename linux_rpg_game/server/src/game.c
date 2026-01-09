#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "game.h"

// 战斗管理器
typedef struct {
    Combat *combats;
    uint32_t max_combats;
    uint32_t next_combat_id;
    pthread_mutex_t lock;
} CombatManager;

// 物品管理器
typedef struct {
    Item *items;
    uint32_t max_items;
    pthread_mutex_t lock;
} ItemManager;

// 技能管理器
typedef struct {
    Skill *skills;
    uint32_t max_skills;
    pthread_mutex_t lock;
} SkillManager;

// 地图管理器
typedef struct {
    Map *maps;
    uint32_t max_maps;
    pthread_mutex_t lock;
} MapManager;

// 全局游戏管理器
static CombatManager g_combat_manager;
static ItemManager g_item_manager;
static SkillManager g_skill_manager;
static MapManager g_map_manager;

// 初始化战斗管理器
static void combat_manager_init()
{
    memset(&g_combat_manager, 0, sizeof(g_combat_manager));
    g_combat_manager.max_combats = 100;
    g_combat_manager.next_combat_id = 1;
    g_combat_manager.combats = (Combat *)malloc(sizeof(Combat) * g_combat_manager.max_combats);
    memset(g_combat_manager.combats, 0, sizeof(Combat) * g_combat_manager.max_combats);
    pthread_mutex_init(&g_combat_manager.lock, NULL);
}

// 初始化物品管理器
static void item_manager_init()
{
    memset(&g_item_manager, 0, sizeof(g_item_manager));
    g_item_manager.max_items = 100;
    g_item_manager.items = (Item *)malloc(sizeof(Item) * g_item_manager.max_items);
    memset(g_item_manager.items, 0, sizeof(Item) * g_item_manager.max_items);
    pthread_mutex_init(&g_item_manager.lock, NULL);

    // 初始化一些默认物品
    Item items[] = {
        {1, "Iron Sword", ITEM_WEAPON, 100, 10, "A basic iron sword"},
        {2, "Leather Armor", ITEM_ARMOR, 80, 5, "A basic leather armor"},
        {3, "Health Potion", ITEM_CONSUMABLE, 50, 50, "Restores 50 health points"},
        {4, "Mana Potion", ITEM_CONSUMABLE, 40, 30, "Restores 30 mana points"},
        {5, "Magic Wand", ITEM_WEAPON, 150, 15, "A magical wand that boosts attack"}
    };

    for (size_t i = 0; i < sizeof(items) / sizeof(items[0]); i++) {
        g_item_manager.items[i] = items[i];
    }
}

// 初始化技能管理器
static void skill_manager_init()
{
    memset(&g_skill_manager, 0, sizeof(g_skill_manager));
    g_skill_manager.max_skills = 50;
    g_skill_manager.skills = (Skill *)malloc(sizeof(Skill) * g_skill_manager.max_skills);
    memset(g_skill_manager.skills, 0, sizeof(Skill) * g_skill_manager.max_skills);
    pthread_mutex_init(&g_skill_manager.lock, NULL);

    // 初始化一些默认技能
    Skill skills[] = {
        {1, "Basic Attack", 0, 0, 10, "A basic attack with your weapon"},
        {2, "Fireball", 20, 5, 30, "Shoot a fireball at your enemy"},
        {3, "Heal", 15, 10, 0, "Heal yourself for 25 health points"},
        {4, "Quick Strike", 10, 3, 15, "A quick strike that deals extra damage"},
        {5, "Shield Bash", 5, 4, 8, "Bash your enemy with your shield, stunning them"}
    };

    for (size_t i = 0; i < sizeof(skills) / sizeof(skills[0]); i++) {
        g_skill_manager.skills[i] = skills[i];
    }
}

// 初始化地图管理器
static void map_manager_init()
{
    memset(&g_map_manager, 0, sizeof(g_map_manager));
    g_map_manager.max_maps = 10;
    g_map_manager.maps = (Map *)malloc(sizeof(Map) * g_map_manager.max_maps);
    memset(g_map_manager.maps, 0, sizeof(Map) * g_map_manager.max_maps);
    pthread_mutex_init(&g_map_manager.lock, NULL);

    // 初始化一个默认地图
    Map *map = &g_map_manager.maps[0];
    map->map_id = 1;
    strcpy(map->name, "Starter Area");
    map->width = 20;
    map->height = 20;
    map->room_id = 1;
    map->cells = (MapCell *)malloc(sizeof(MapCell) * map->width * map->height);
    memset(map->cells, 0, sizeof(MapCell) * map->width * map->height);

    // 生成简单的地图：周围是墙，中间是地板
    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            MapCell *cell = &map->cells[y * map->width + x];
            if (x == 0 || x == map->width - 1 || y == 0 || y == map->height - 1) {
                cell->type = MAP_CELL_WALL;
                cell->display_char = '#';
                cell->color = 4; // 红色
            } else {
                cell->type = MAP_CELL_FLOOR;
                cell->display_char = '.';
                cell->color = 2; // 绿色
            }
        }
    }

    // 添加一些怪物和物品
    map->cells[5 * map->width + 5].type = MAP_CELL_MONSTER;
    map->cells[5 * map->width + 5].display_char = 'M';
    map->cells[5 * map->width + 5].color = 1; // 蓝色

    map->cells[10 * map->width + 10].type = MAP_CELL_CHEST;
    map->cells[10 * map->width + 10].display_char = 'C';
    map->cells[10 * map->width + 10].color = 3; // 黄色

    map->cells[15 * map->width + 15].type = MAP_CELL_NPC;
    map->cells[15 * map->width + 15].display_char = 'N';
    map->cells[15 * map->width + 15].color = 5; // 青色
}

// 初始化游戏
void game_init()
{
    // 初始化随机数种子
    srand(time(NULL));

    // 初始化各个管理器
    combat_manager_init();
    item_manager_init();
    skill_manager_init();
    map_manager_init();

    printf("Game initialized\n");
}

// 销毁游戏
void game_destroy()
{
    // 销毁战斗管理器
    if (g_combat_manager.combats) {
        free(g_combat_manager.combats);
    }
    pthread_mutex_destroy(&g_combat_manager.lock);

    // 销毁物品管理器
    if (g_item_manager.items) {
        free(g_item_manager.items);
    }
    pthread_mutex_destroy(&g_item_manager.lock);

    // 销毁技能管理器
    if (g_skill_manager.skills) {
        free(g_skill_manager.skills);
    }
    pthread_mutex_destroy(&g_skill_manager.lock);

    // 销毁地图管理器
    for (uint32_t i = 0; i < g_map_manager.max_maps; i++) {
        if (g_map_manager.maps[i].cells) {
            free(g_map_manager.maps[i].cells);
        }
    }
    if (g_map_manager.maps) {
        free(g_map_manager.maps);
    }
    pthread_mutex_destroy(&g_map_manager.lock);

    printf("Game destroyed\n");
}

// 开始战斗
int combat_start(uint32_t attacker_id, uint32_t defender_id)
{
    pthread_mutex_lock(&g_combat_manager.lock);

    // 查找空闲战斗槽位
    int slot = -1;
    for (uint32_t i = 0; i < g_combat_manager.max_combats; i++) {
        if (g_combat_manager.combats[i].status == COMBAT_STATUS_NOT_IN_COMBAT) {
            slot = i;
            break;
        }
    }

    if (slot == -1) {
        pthread_mutex_unlock(&g_combat_manager.lock);
        return -1; // 战斗槽位已满
    }

    // 初始化战斗
    Combat *combat = &g_combat_manager.combats[slot];
    combat->combat_id = g_combat_manager.next_combat_id++;
    combat->attacker_id = attacker_id;
    combat->defender_id = defender_id;
    combat->status = COMBAT_STATUS_IN_COMBAT;
    combat->turn_count = 0;
    combat->start_time = time(NULL);

    pthread_mutex_unlock(&g_combat_manager.lock);

    printf("Combat started: attacker=%d, defender=%d, combat_id=%d\n", 
           attacker_id, defender_id, combat->combat_id);

    return combat->combat_id;
}

// 战斗攻击
int combat_attack(uint32_t combat_id, uint32_t attacker_id, uint32_t skill_id)
{
    pthread_mutex_lock(&g_combat_manager.lock);

    // 查找战斗
    Combat *combat = NULL;
    for (uint32_t i = 0; i < g_combat_manager.max_combats; i++) {
        if (g_combat_manager.combats[i].combat_id == combat_id) {
            combat = &g_combat_manager.combats[i];
            break;
        }
    }

    if (!combat || combat->status != COMBAT_STATUS_IN_COMBAT) {
        pthread_mutex_unlock(&g_combat_manager.lock);
        return -1; // 战斗不存在或已结束
    }

    // 检查攻击者是否为战斗参与者
    if (combat->attacker_id != attacker_id && combat->defender_id != attacker_id) {
        pthread_mutex_unlock(&g_combat_manager.lock);
        return -2; // 攻击者不是战斗参与者
    }

    // 增加回合数
    combat->turn_count++;

    // 获取技能信息
    Skill *skill = get_skill_by_id(skill_id);
    if (!skill) {
        pthread_mutex_unlock(&g_combat_manager.lock);
        return -3; // 技能不存在
    }

    // 获取攻击者和防御者信息
    User *attacker = get_user_by_id(attacker_id);
    User *defender = get_user_by_id(
        attacker_id == combat->attacker_id ? combat->defender_id : combat->attacker_id);

    if (!attacker || !defender) {
        pthread_mutex_unlock(&g_combat_manager.lock);
        return -4; // 用户不存在
    }

    // 计算伤害
    uint32_t damage = skill->damage + attacker->attack - defender->defense / 2;
    if (damage < 1) {
        damage = 1; // 最低伤害为1
    }

    // 应用伤害
    if (defender->health > damage) {
        defender->health -= damage;
    } else {
        defender->health = 0;
    }

    // 检查战斗是否结束
    if (defender->health == 0) {
        combat->status = attacker_id == combat->attacker_id ? 
            COMBAT_STATUS_VICTORY : COMBAT_STATUS_DEFEAT;
    }

    pthread_mutex_unlock(&g_combat_manager.lock);

    printf("Combat %d: Turn %d, Attacker %d used %s, dealing %d damage to Defender %d (Health: %d)\n",
           combat_id, combat->turn_count, attacker_id, skill->name, damage, 
           defender->user_id, defender->health);

    return damage;
}

// 结束战斗
int combat_end(uint32_t combat_id, CombatResult *result)
{
    pthread_mutex_lock(&g_combat_manager.lock);

    // 查找战斗
    Combat *combat = NULL;
    for (uint32_t i = 0; i < g_combat_manager.max_combats; i++) {
        if (g_combat_manager.combats[i].combat_id == combat_id) {
            combat = &g_combat_manager.combats[i];
            break;
        }
    }

    if (!combat || combat->status == COMBAT_STATUS_NOT_IN_COMBAT) {
        pthread_mutex_unlock(&g_combat_manager.lock);
        return -1; // 战斗不存在或未开始
    }

    // 计算战斗结果
    if (result) {
        result->combat_id = combat_id;
        if (combat->status == COMBAT_STATUS_VICTORY) {
            result->winner_id = combat->attacker_id;
            result->loser_id = combat->defender_id;
        } else if (combat->status == COMBAT_STATUS_DEFEAT) {
            result->winner_id = combat->defender_id;
            result->loser_id = combat->attacker_id;
        } else {
            result->winner_id = 0;
            result->loser_id = 0;
        }
        
        // 计算获得的经验值和金币
        result->experience_gained = 100 + rand() % 100;
        result->gold_gained = 50 + rand() % 50;
        result->item_dropped = rand() % 10 == 0 ? (rand() % 5) + 1 : 0; // 10%概率掉落物品
    }

    // 重置战斗状态
    memset(combat, 0, sizeof(Combat));
    combat->status = COMBAT_STATUS_NOT_IN_COMBAT;

    pthread_mutex_unlock(&g_combat_manager.lock);

    printf("Combat %d ended\n", combat_id);

    return 0;
}

// 根据ID获取物品
Item *get_item_by_id(uint32_t item_id)
{
    pthread_mutex_lock(&g_item_manager.lock);

    for (uint32_t i = 0; i < g_item_manager.max_items; i++) {
        if (g_item_manager.items[i].item_id == item_id) {
            pthread_mutex_unlock(&g_item_manager.lock);
            return &g_item_manager.items[i];
        }
    }

    pthread_mutex_unlock(&g_item_manager.lock);
    return NULL;
}

// 使用物品
int item_use(uint32_t user_id, uint32_t item_id)
{
    // 获取用户
    User *user = get_user_by_id(user_id);
    if (!user) {
        return -1; // 用户不存在
    }

    // 获取物品
    Item *item = get_item_by_id(item_id);
    if (!item) {
        return -2; // 物品不存在
    }

    // 根据物品类型使用物品
    switch (item->type) {
        case ITEM_CONSUMABLE:
            // 消耗品，恢复生命值或魔法值
            if (strstr(item->name, "Health")) {
                user->health += item->effect;
                printf("User %d used %s, recovered %d health\n", 
                       user_id, item->name, item->effect);
            } else if (strstr(item->name, "Mana")) {
                user->mana += item->effect;
                printf("User %d used %s, recovered %d mana\n", 
                       user_id, item->name, item->effect);
            }
            break;
        default:
            return -3; // 该物品类型不能直接使用
    }

    return 0;
}

// 装备物品
int item_equip(uint32_t _user_id, uint32_t _item_id)
{
    // 简化实现，实际项目中应实现完整的装备系统
    return 0;
}

// 卸下物品
int item_unequip(uint32_t _user_id, uint32_t _item_id)
{
    // 简化实现，实际项目中应实现完整的装备系统
    return 0;
}

// 根据ID获取技能
Skill *get_skill_by_id(uint32_t skill_id)
{
    pthread_mutex_lock(&g_skill_manager.lock);

    for (uint32_t i = 0; i < g_skill_manager.max_skills; i++) {
        if (g_skill_manager.skills[i].skill_id == skill_id) {
            pthread_mutex_unlock(&g_skill_manager.lock);
            return &g_skill_manager.skills[i];
        }
    }

    pthread_mutex_unlock(&g_skill_manager.lock);
    return NULL;
}



// 根据ID获取地图
Map *get_map_by_id(uint32_t map_id)
{
    pthread_mutex_lock(&g_map_manager.lock);

    for (uint32_t i = 0; i < g_map_manager.max_maps; i++) {
        if (g_map_manager.maps[i].map_id == map_id) {
            pthread_mutex_unlock(&g_map_manager.lock);
            return &g_map_manager.maps[i];
        }
    }

    pthread_mutex_unlock(&g_map_manager.lock);
    return NULL;
}

// 地图移动
int map_move(uint32_t _user_id, int _dx, int _dy)
{
    // 简化实现，实际项目中应实现完整的地图移动系统
    return 0;
}

// 地图探索
int map_explore(uint32_t _user_id, uint32_t _map_id, int _x, int _y)
{
    // 简化实现，实际项目中应实现完整的地图探索系统
    return 0;
}

// 添加经验值
int experience_add(uint32_t user_id, uint32_t experience)
{
    User *user = get_user_by_id(user_id);
    if (!user) {
        return -1;
    }

    user->experience += experience;
    printf("User %d gained %d experience (Total: %d)\n", 
           user_id, experience, user->experience);

    // 检查是否可以升级
    uint32_t required_exp = user->level * 100;
    if (user->experience >= required_exp) {
        return level_up(user_id);
    }

    return 0;
}

// 升级
int level_up(uint32_t user_id)
{
    User *user = get_user_by_id(user_id);
    if (!user) {
        return -1;
    }

    // 升级
    user->level++;
    user->experience = 0;
    
    // 增加属性
    user->health += 20;
    user->mana += 10;
    user->attack += 3;
    user->defense += 2;

    printf("User %d leveled up to level %d!\n", user_id, user->level);
    printf("New stats: Health=%d, Mana=%d, Attack=%d, Defense=%d\n", 
           user->health, user->mana, user->attack, user->defense);

    return user->level;
}

// 处理游戏命令
int game_handle_command(uint32_t user_id, const char *command)
{
    // 解析命令
    char cmd[32];
    char arg1[64];
    char arg2[64];
    sscanf(command, "%s %s %s", cmd, arg1, arg2);

    // 处理不同命令
    if (strcmp(cmd, "attack") == 0) {
        // 攻击命令
        uint32_t target_id = atoi(arg1);
        uint32_t combat_id = combat_start(user_id, target_id);
        if (combat_id > 0) {
            // 使用技能1（基础攻击）
            combat_attack(combat_id, user_id, 1);
        }
    } else if (strcmp(cmd, "use") == 0) {
        // 使用物品
        uint32_t item_id = atoi(arg1);
        item_use(user_id, item_id);
    } else if (strcmp(cmd, "skill") == 0) {
        // 使用技能
        uint32_t skill_id = atoi(arg1);
        uint32_t target_id = atoi(arg2);
        skill_use(user_id, target_id, skill_id);
    } else if (strcmp(cmd, "move") == 0) {
        // 移动
        int dx = atoi(arg1);
        int dy = atoi(arg2);
        map_move(user_id, dx, dy);
    } else if (strcmp(cmd, "explore") == 0) {
        // 探索
        int x = atoi(arg1);
        int y = atoi(arg2);
        map_explore(user_id, 1, x, y);
    } else {
        printf("Unknown command: %s\n", cmd);
        return -1;
    }

    return 0;
}
