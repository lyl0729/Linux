#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include <stdint.h>
#include "user_manager.h"
#include "game.h"

// 数据持久化API
int persistence_init(const char *data_dir);
void persistence_destroy();

// 用户数据持久化
int save_user(const User *user);
int load_users();

// 物品数据持久化
int save_item(const Item *item);
int load_items();

// 技能数据持久化
int save_skill(const Skill *skill);
int load_skills();

// 地图数据持久化
int save_map(const Map *map);
int load_maps();

// 保存所有数据
int save_all_data();

// 加载所有数据
int load_all_data();

#endif // PERSISTENCE_H
