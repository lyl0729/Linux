#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "user_manager.h"

// 战斗状态
typedef enum {
    COMBAT_STATUS_NOT_IN_COMBAT,
    COMBAT_STATUS_IN_COMBAT,
    COMBAT_STATUS_VICTORY,
    COMBAT_STATUS_DEFEAT
} CombatStatus;

// 战斗结构体
typedef struct {
    uint32_t combat_id;         // 战斗ID
    uint32_t attacker_id;       // 攻击者ID
    uint32_t defender_id;       // 防御者ID
    CombatStatus status;        // 战斗状态
    uint32_t turn_count;        // 回合数
    time_t start_time;          // 战斗开始时间
} Combat;

// 战斗结果
typedef struct {
    uint32_t combat_id;         // 战斗ID
    uint32_t winner_id;         // 胜利者ID
    uint32_t loser_id;          // 失败者ID
    uint32_t experience_gained; // 获得的经验值
    uint32_t gold_gained;       // 获得的金币
    uint32_t item_dropped;      // 掉落的物品ID（0表示无）
} CombatResult;

// 物品结构体
typedef struct {
    uint32_t item_id;           // 物品ID
    char name[MAX_ITEM_NAME_LEN];
    ItemType type;              // 物品类型
    uint32_t value;             // 物品价值
    uint32_t effect;            // 物品效果值
    char description[128];      // 物品描述
} Item;

// 技能结构体
typedef struct {
    uint32_t skill_id;          // 技能ID
    char name[MAX_SKILL_NAME_LEN];
    uint32_t mana_cost;         // 魔法消耗
    uint32_t cooldown;          // 冷却时间（秒）
    uint32_t damage;            // 伤害值
    char description[128];      // 技能描述
} Skill;

// 地图单元格类型
typedef enum {
    MAP_CELL_EMPTY,
    MAP_CELL_WALL,
    MAP_CELL_FLOOR,
    MAP_CELL_DOOR,
    MAP_CELL_CHEST,
    MAP_CELL_MONSTER,
    MAP_CELL_NPC
} MapCellType;

// 地图单元格
typedef struct {
    MapCellType type;           // 单元格类型
    uint32_t entity_id;         // 实体ID（怪物、NPC或物品）
    char display_char;          // 显示字符
    uint8_t color;              // 显示颜色
} MapCell;

// 地图结构体
typedef struct {
    uint32_t map_id;            // 地图ID
    char name[MAX_MAP_NAME_LEN];
    int width;                  // 地图宽度
    int height;                 // 地图高度
    MapCell *cells;             // 地图单元格
    uint32_t room_id;           // 所属房间ID
} Map;

// 游戏API
void game_init();
void game_destroy();

// 战斗系统
int combat_start(uint32_t attacker_id, uint32_t defender_id);
int combat_attack(uint32_t combat_id, uint32_t attacker_id, uint32_t skill_id);
int combat_end(uint32_t combat_id, CombatResult *result);

// 物品系统
Item *get_item_by_id(uint32_t item_id);
int item_use(uint32_t user_id, uint32_t item_id);
int item_equip(uint32_t user_id, uint32_t item_id);
int item_unequip(uint32_t user_id, uint32_t item_id);

// 技能系统
Skill *get_skill_by_id(uint32_t skill_id);
int skill_learn(uint32_t user_id, uint32_t skill_id);
int skill_use(uint32_t user_id, uint32_t target_id, uint32_t skill_id);

// 地图系统
Map *get_map_by_id(uint32_t map_id);
int map_move(uint32_t user_id, int dx, int dy);
int map_explore(uint32_t user_id, uint32_t map_id, int x, int y);

// 经验和等级系统
int experience_add(uint32_t user_id, uint32_t experience);
int level_up(uint32_t user_id);

// 游戏命令处理
int game_handle_command(uint32_t user_id, const char *command);

#endif // GAME_H
