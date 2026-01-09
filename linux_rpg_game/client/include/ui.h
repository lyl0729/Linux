#ifndef UI_H
#define UI_H

#include <curses.h>
#include "client.h"

// 颜色定义
typedef enum {
    COLOR_TECH_CYAN = 1,
    COLOR_TECH_GREEN,
    COLOR_TECH_PURPLE,
    COLOR_TECH_YELLOW,
    COLOR_TECH_RED,
    COLOR_TECH_BLUE,
    COLOR_TECH_WHITE,
    COLOR_TECH_BLACK,
    COLOR_TECH_NEON_GREEN,
    COLOR_TECH_NEON_BLUE,
    COLOR_TECH_NEON_PURPLE,
    COLOR_TECH_NEON_PINK,
    COLOR_TECH_ORANGE,
    COLOR_TECH_SILVER
} TechColor;

// 窗口结构体
typedef struct {
    WINDOW *main_win;
    WINDOW *status_win;
    WINDOW *chat_win;
    WINDOW *input_win;
    WINDOW *menu_win;
    WINDOW *map_win;
    WINDOW *inventory_win;
    WINDOW *skills_win;
    WINDOW *quests_win;
    Client *client;
    int width;
    int height;
    pthread_mutex_t win_lock;
    // 动态效果相关
    int animation_frame;
    time_t last_animation_update;
} UI;

// UI API
UI *ui_create(Client *client);
void ui_init(UI *ui);
void ui_destroy(UI *ui);

// 显示登录界面
int ui_show_login(UI *ui, char *username, char *password);

// 显示注册界面
int ui_show_register(UI *ui, char *username, char *password, char *nickname);

// 显示主游戏界面
void ui_show_main(UI *ui);

// 更新状态窗口
void ui_update_status(UI *ui);

// 更新地图窗口
void ui_update_map(UI *ui);

// 更新技能窗口
void ui_update_skills(UI *ui);

// 更新任务窗口
void ui_update_quests(UI *ui);

// 更新背包窗口
void ui_update_inventory(UI *ui);

// 添加聊天消息
void ui_add_chat_message(UI *ui, const char *sender, const char *message);

// 获取用户输入
int ui_get_input(UI *ui, char *buffer, int max_len);

// 绘制科技感边框
void ui_draw_tech_border(WINDOW *win, const char *title);

// 绘制科技感背景
void ui_draw_tech_background(WINDOW *win);

// 绘制加载动画
void ui_draw_loading(UI *ui, const char *message);

// 绘制动态效果
void ui_draw_dynamic_effects(UI *ui);

// 显示错误消息
void ui_show_error(UI *ui, const char *message);

// 显示成功消息
void ui_show_success(UI *ui, const char *message);

#endif // UI_H
