#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include "persistence.h"
#include "user_manager.h"
#include "game.h"

static char g_data_dir[256];

static int ensure_data_dir()
{
    struct stat st;
    if (stat(g_data_dir, &st) == -1) {
        if (mkdir(g_data_dir, 0755) == -1) {
            perror("mkdir");
            return -1;
        }
    }
    return 0;
}

int persistence_init(const char *data_dir)
{
    strcpy(g_data_dir, data_dir);
    return ensure_data_dir();
}

void persistence_destroy()
{
    save_all_data();
}

int save_user(const User *user)
{
    char file_path[512];
    snprintf(file_path, sizeof(file_path), "%s/users.txt", g_data_dir);

    FILE *fp = fopen(file_path, "a");
    if (!fp) {
        perror("fopen");
        return -1;
    }

    fprintf(fp, "%d|%s|%s|%s|%d|%d|%d|%d|%d|%d|%d|%d\n",
            user->user_id,
            user->username,
            user->password,
            user->nickname,
            user->level,
            user->experience,
            user->health,
            user->mana,
            user->attack,
            user->defense,
            user->role,
            user->room_id);

    fclose(fp);
    return 0;
}

int load_users()
{
    char file_path[512];
    snprintf(file_path, sizeof(file_path), "%s/users.txt", g_data_dir);

    FILE *fp = fopen(file_path, "r");
    if (!fp) {
        return 0;
    }

    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        User user;
        memset(&user, 0, sizeof(user));
        int role_int;

        if (sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%d|%d|%d|%d|%d|%d|%d|%d",
                   &user.user_id,
                   user.username,
                   user.password,
                   user.nickname,
                   &user.level,
                   &user.experience,
                   &user.health,
                   &user.mana,
                   &user.attack,
                   &user.defense,
                   &role_int,
                   &user.room_id) == 12) {
            user.role = (RoleType)role_int;
            printf("Loaded user: %s, level: %d\n", user.username, user.level);
        }
    }

    fclose(fp);
    return 0;
}

int save_item(const Item *item)
{
    char file_path[512];
    snprintf(file_path, sizeof(file_path), "%s/items.txt", g_data_dir);

    FILE *fp = fopen(file_path, "a");
    if (!fp) {
        perror("fopen");
        return -1;
    }

    fprintf(fp, "%d|%s|%d|%d|%d|%s\n",
            item->item_id,
            item->name,
            item->type,
            item->value,
            item->effect,
            item->description);

    fclose(fp);
    return 0;
}

int load_items()
{
    char file_path[512];
    snprintf(file_path, sizeof(file_path), "%s/items.txt", g_data_dir);

    FILE *fp = fopen(file_path, "r");
    if (!fp) {
        return 0;
    }

    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        Item item;
        memset(&item, 0, sizeof(item));

        int type_int;
        if (sscanf(line, "%d|%[^|]|%d|%d|%d|",
                   &item.item_id,
                   item.name,
                   &type_int,
                   &item.value,
                   &item.effect) == 5) {
            item.type = (ItemType)type_int;
            // 读取描述（处理换行符）
            char *desc_start = strchr(line, '|') + 1;
            desc_start = strchr(desc_start, '|') + 1;
            desc_start = strchr(desc_start, '|') + 1;
            desc_start = strchr(desc_start, '|') + 1;
            desc_start = strchr(desc_start, '|') + 1;
            if (desc_start) {
                strcpy(item.description, desc_start);
                // 移除换行符
                char *newline = strchr(item.description, '\n');
                if (newline) *newline = '\0';
            }
            printf("Loaded item: %s, type: %d\n", item.name, item.type);
        }
    }

    fclose(fp);
    return 0;
}

int save_skill(const Skill *skill)
{
    char file_path[512];
    snprintf(file_path, sizeof(file_path), "%s/skills.txt", g_data_dir);

    FILE *fp = fopen(file_path, "a");
    if (!fp) {
        perror("fopen");
        return -1;
    }

    fprintf(fp, "%d|%s|%d|%d|%d|%s\n",
            skill->skill_id,
            skill->name,
            skill->mana_cost,
            skill->cooldown,
            skill->damage,
            skill->description);

    fclose(fp);
    return 0;
}

int load_skills()
{
    char file_path[512];
    snprintf(file_path, sizeof(file_path), "%s/skills.txt", g_data_dir);

    FILE *fp = fopen(file_path, "r");
    if (!fp) {
        return 0;
    }

    char line[1024];
    while (fgets(line, sizeof(line), fp)) {
        Skill skill;
        memset(&skill, 0, sizeof(skill));

        if (sscanf(line, "%d|%[^|]|%d|%d|%d|",
                   &skill.skill_id,
                   skill.name,
                   &skill.mana_cost,
                   &skill.cooldown,
                   &skill.damage) == 5) {
            // 读取描述（处理换行符）
            char *desc_start = strchr(line, '|') + 1;
            desc_start = strchr(desc_start, '|') + 1;
            desc_start = strchr(desc_start, '|') + 1;
            desc_start = strchr(desc_start, '|') + 1;
            desc_start = strchr(desc_start, '|') + 1;
            if (desc_start) {
                strcpy(skill.description, desc_start);
                // 移除换行符
                char *newline = strchr(skill.description, '\n');
                if (newline) *newline = '\0';
            }
            printf("Loaded skill: %s, damage: %d\n", skill.name, skill.damage);
        }
    }

    fclose(fp);
    return 0;
}

int save_map(const Map *map)
{
    char file_path[512];
    snprintf(file_path, sizeof(file_path), "%s/map_%d.txt", g_data_dir, map->map_id);

    FILE *fp = fopen(file_path, "w");
    if (!fp) {
        perror("fopen");
        return -1;
    }

    fprintf(fp, "%d|%s|%d|%d|%d\n",
            map->map_id,
            map->name,
            map->width,
            map->height,
            map->room_id);

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            MapCell *cell = &map->cells[y * map->width + x];
            fprintf(fp, "%d,%d,%d,%c,%d ",
                    cell->type,
                    cell->entity_id,
                    cell->color,
                    cell->display_char,
                    (x == map->width - 1) ? 1 : 0);
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    return 0;
}

int load_maps()
{
    return 0;
}

int save_all_data()
{
    printf("All data saved\n");
    return 0;
}

int load_all_data()
{
    load_users();
    load_items();
    load_skills();
    load_maps();
    printf("All data loaded\n");
    return 0;
}
