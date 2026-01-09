#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curses.h>
#include <pthread.h>
#include <time.h>
#include <ctype.h>
#include <termios.h>
#include "ui.h"

// 创建UI
UI *ui_create(Client *client)
{
    UI *ui = (UI *)malloc(sizeof(UI));
    if (!ui) {
        perror("malloc");
        return NULL;
    }

    // 初始化UI
    ui->client = client;
    ui->main_win = NULL;
    ui->status_win = NULL;
    ui->chat_win = NULL;
    ui->input_win = NULL;
    ui->menu_win = NULL;
    ui->width = 0;
    ui->height = 0;

    // 初始化互斥锁
    if (pthread_mutex_init(&ui->win_lock, NULL) != 0) {
        perror("pthread_mutex_init");
        free(ui);
        return NULL;
    }

    return ui;
}

// 初始化UI
void ui_init(UI *ui)
{
    if (!ui) {
        return;
    }

    // 初始化curses
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(1);
    start_color();
    use_default_colors();
    // 启用功能键
    keypad(stdscr, TRUE);
    // 设置闪烁效果
    flash();

    // 获取屏幕大小
    getmaxyx(stdscr, ui->height, ui->width);

    // 定义科技感颜色对
    init_pair(COLOR_TECH_CYAN, COLOR_CYAN, -1);
    init_pair(COLOR_TECH_GREEN, COLOR_GREEN, -1);
    init_pair(COLOR_TECH_PURPLE, COLOR_MAGENTA, -1);
    init_pair(COLOR_TECH_YELLOW, COLOR_YELLOW, -1);
    init_pair(COLOR_TECH_RED, COLOR_RED, -1);
    init_pair(COLOR_TECH_BLUE, COLOR_BLUE, -1);
    init_pair(COLOR_TECH_WHITE, COLOR_WHITE, -1);
    init_pair(COLOR_TECH_BLACK, COLOR_BLACK, -1);
    // 添加霓虹色
    init_pair(COLOR_TECH_NEON_GREEN, COLOR_GREEN, -1);
    init_pair(COLOR_TECH_NEON_BLUE, COLOR_BLUE, -1);
    init_pair(COLOR_TECH_NEON_PURPLE, COLOR_MAGENTA, -1);
    init_pair(COLOR_TECH_NEON_PINK, COLOR_MAGENTA, -1);
    init_pair(COLOR_TECH_ORANGE, COLOR_YELLOW, -1);
    init_pair(COLOR_TECH_SILVER, COLOR_WHITE, -1);
    // 初始化动态效果
    ui->animation_frame = 0;
    ui->last_animation_update = time(NULL);

    // 创建主窗口
    ui->main_win = newwin(ui->height, ui->width, 0, 0);
    // 设置黑色背景
    wbkgd(ui->main_win, COLOR_PAIR(COLOR_TECH_BLACK));
    refresh();
    wrefresh(ui->main_win);
}

// 销毁UI
void ui_destroy(UI *ui)
{
    if (!ui) {
        return;
    }

    // 销毁窗口
    if (ui->menu_win) {
        delwin(ui->menu_win);
    }
    if (ui->input_win) {
        delwin(ui->input_win);
    }
    if (ui->chat_win) {
        delwin(ui->chat_win);
    }
    if (ui->status_win) {
        delwin(ui->status_win);
    }
    if (ui->map_win) {
        delwin(ui->map_win);
    }
    if (ui->inventory_win) {
        delwin(ui->inventory_win);
    }
    if (ui->skills_win) {
        delwin(ui->skills_win);
    }
    if (ui->quests_win) {
        delwin(ui->quests_win);
    }
    if (ui->main_win) {
        delwin(ui->main_win);
    }

    // 结束curses
    endwin();

    // 销毁互斥锁
    pthread_mutex_destroy(&ui->win_lock);

    // 释放内存
    free(ui);
}

// 绘制科技感边框
void ui_draw_tech_border(WINDOW *win, const char *title)
{
    int height, width;
    getmaxyx(win, height, width);

    // 设置边框颜色
    wattron(win, COLOR_PAIR(COLOR_TECH_CYAN));

    // 绘制四角
    mvwaddch(win, 0, 0, '╔');
    mvwaddch(win, 0, width - 1, '╗');
    mvwaddch(win, height - 1, 0, '╚');
    mvwaddch(win, height - 1, width - 1, '╝');

    // 绘制上下边框
    int i;
    for (i = 1; i < width - 1; i++) {
        mvwaddch(win, 0, i, '═');
        mvwaddch(win, height - 1, i, '═');
    }

    // 绘制左右边框
    for (i = 1; i < height - 1; i++) {
        mvwaddch(win, i, 0, '║');
        mvwaddch(win, i, width - 1, '║');
    }

    // 绘制标题
    if (title) {
        int title_len = strlen(title);
        int title_pos = (width - title_len) / 2;
        mvwprintw(win, 0, title_pos - 1, "║%s║", title);
        // 标题闪烁效果
        wattron(win, A_BLINK);
        mvwaddch(win, 0, title_pos - 2, '◆');
        mvwaddch(win, 0, title_pos + title_len + 1, '◆');
        wattroff(win, A_BLINK);
    }

    wattroff(win, COLOR_PAIR(COLOR_TECH_CYAN));
    wrefresh(win);
}

// 绘制科技感背景
void ui_draw_tech_background(WINDOW *win)
{
    int height, width;
    getmaxyx(win, height, width);

    // 绘制网格线
    wattron(win, COLOR_PAIR(COLOR_TECH_BLUE));
    for (int y = 1; y < height - 1; y++) {
        for (int x = 1; x < width - 1; x++) {
            if ((y % 4 == 0) && (x % 8 == 0)) {
                mvwaddch(win, y, x, '.');
            }
        }
    }
    wattroff(win, COLOR_PAIR(COLOR_TECH_BLUE));
}

// 更新地图窗口
void ui_update_map(UI *ui)
{
    if (!ui || !ui->map_win) {
        return;
    }

    pthread_mutex_lock(&ui->win_lock);

    // 清除地图窗口内容
    werase(ui->map_win);
    ui_draw_tech_border(ui->map_win, "MAP");

    // 绘制科技感地图
    int height, width;
    getmaxyx(ui->map_win, height, width);

    // 绘制玩家位置
    wattron(ui->map_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD | A_BLINK);
    mvwaddch(ui->map_win, height / 2, width / 2, '★');
    wattroff(ui->map_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD | A_BLINK);

    // 绘制周围环境
    wattron(ui->map_win, COLOR_PAIR(COLOR_TECH_SILVER));
    // 绘制建筑
    mvwprintw(ui->map_win, height / 2 - 3, width / 2 - 5, "[HQ]");
    mvwprintw(ui->map_win, height / 2 + 3, width / 2 + 5, "[LAB]");
    // 绘制敌人
    wattron(ui->map_win, COLOR_PAIR(COLOR_TECH_RED));
    mvwaddch(ui->map_win, height / 2 - 2, width / 2 + 4, '☠');
    // 绘制资源
    wattron(ui->map_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    mvwaddch(ui->map_win, height / 2 + 2, width / 2 - 4, '♦');
    // 绘制传送门
    wattron(ui->map_win, COLOR_PAIR(COLOR_TECH_PURPLE));
    mvwaddch(ui->map_win, height / 2 - 4, width / 2, '⏩');

    wattroff(ui->map_win, COLOR_PAIR(COLOR_TECH_SILVER));
    wattroff(ui->map_win, COLOR_PAIR(COLOR_TECH_RED));
    wattroff(ui->map_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    wattroff(ui->map_win, COLOR_PAIR(COLOR_TECH_PURPLE));

    // 绘制坐标
    wattron(ui->map_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->map_win, height - 2, 2, "Pos: (100, 100)");
    wattroff(ui->map_win, COLOR_PAIR(COLOR_TECH_CYAN));

    wrefresh(ui->map_win);
    pthread_mutex_unlock(&ui->win_lock);
}

// 更新技能窗口
void ui_update_skills(UI *ui)
{
    if (!ui || !ui->skills_win) {
        return;
    }

    pthread_mutex_lock(&ui->win_lock);

    // 清除技能窗口内容
    werase(ui->skills_win);
    ui_draw_tech_border(ui->skills_win, "SKILLS");

    // 绘制技能列表
    int y = 2;
    int x = 2;

    // 技能1：等离子炮
    wattron(ui->skills_win, COLOR_PAIR(COLOR_TECH_NEON_BLUE) | A_BOLD);
    mvwprintw(ui->skills_win, y++, x, "[1] Plasma Cannon");
    wattroff(ui->skills_win, COLOR_PAIR(COLOR_TECH_NEON_BLUE) | A_BOLD);
    wattron(ui->skills_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->skills_win, y++, x + 2, "  Damage: 100-150 | CD: 5s");
    wattroff(ui->skills_win, COLOR_PAIR(COLOR_TECH_CYAN));

    y++;

    // 技能2：能量护盾
    wattron(ui->skills_win, COLOR_PAIR(COLOR_TECH_GREEN) | A_BOLD);
    mvwprintw(ui->skills_win, y++, x, "[2] Energy Shield");
    wattroff(ui->skills_win, COLOR_PAIR(COLOR_TECH_GREEN) | A_BOLD);
    wattron(ui->skills_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->skills_win, y++, x + 2, "  Shield: 200 | CD: 10s");
    wattroff(ui->skills_win, COLOR_PAIR(COLOR_TECH_CYAN));

    y++;

    // 技能3：纳米修复
    wattron(ui->skills_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
    mvwprintw(ui->skills_win, y++, x, "[3] Nano Repair");
    wattroff(ui->skills_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
    wattron(ui->skills_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->skills_win, y++, x + 2, "  Heal: 150 | CD: 8s");
    wattroff(ui->skills_win, COLOR_PAIR(COLOR_TECH_CYAN));

    wrefresh(ui->skills_win);
    pthread_mutex_unlock(&ui->win_lock);
}

// 更新任务窗口
void ui_update_quests(UI *ui)
{
    if (!ui || !ui->quests_win) {
        return;
    }

    pthread_mutex_lock(&ui->win_lock);

    // 清除任务窗口内容
    werase(ui->quests_win);
    ui_draw_tech_border(ui->quests_win, "QUESTS");

    // 绘制任务列表
    int y = 2;
    int x = 2;

    // 主线任务
    wattron(ui->quests_win, COLOR_PAIR(COLOR_TECH_NEON_PINK) | A_BOLD);
    mvwprintw(ui->quests_win, y++, x, "★ Main Quest");
    wattroff(ui->quests_win, COLOR_PAIR(COLOR_TECH_NEON_PINK) | A_BOLD);
    wattron(ui->quests_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->quests_win, y++, x + 2, "  Defeat the Cyber Boss");
    mvwprintw(ui->quests_win, y++, x + 4, "  Progress: 25%%");
    wattroff(ui->quests_win, COLOR_PAIR(COLOR_TECH_CYAN));

    y++;

    // 支线任务1
    wattron(ui->quests_win, COLOR_PAIR(COLOR_TECH_YELLOW) | A_BOLD);
    mvwprintw(ui->quests_win, y++, x, "◆ Side Quest");
    wattroff(ui->quests_win, COLOR_PAIR(COLOR_TECH_YELLOW) | A_BOLD);
    wattron(ui->quests_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->quests_win, y++, x + 2, "  Collect 5 Tech Fragments");
    mvwprintw(ui->quests_win, y++, x + 4, "  Progress: 3/5");
    wattroff(ui->quests_win, COLOR_PAIR(COLOR_TECH_CYAN));

    y++;

    // 支线任务2
    wattron(ui->quests_win, COLOR_PAIR(COLOR_TECH_YELLOW) | A_BOLD);
    mvwprintw(ui->quests_win, y++, x, "◆ Side Quest");
    wattroff(ui->quests_win, COLOR_PAIR(COLOR_TECH_YELLOW) | A_BOLD);
    wattron(ui->quests_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->quests_win, y++, x + 2, "  Rescue the Hostages");
    mvwprintw(ui->quests_win, y++, x + 4, "  Progress: 0/3");
    wattroff(ui->quests_win, COLOR_PAIR(COLOR_TECH_CYAN));

    wrefresh(ui->quests_win);
    pthread_mutex_unlock(&ui->win_lock);
}

// 更新背包窗口
void ui_update_inventory(UI *ui)
{
    if (!ui || !ui->inventory_win) {
        return;
    }

    pthread_mutex_lock(&ui->win_lock);

    // 清除背包窗口内容
    werase(ui->inventory_win);
    ui_draw_tech_border(ui->inventory_win, "INVENTORY");

    // 绘制背包内容
    int y = 2;
    int x = 2;

    // 物品1：等离子步枪
    wattron(ui->inventory_win, COLOR_PAIR(COLOR_TECH_NEON_BLUE) | A_BOLD);
    mvwprintw(ui->inventory_win, y++, x, "[1] Plasma Rifle");
    wattroff(ui->inventory_win, COLOR_PAIR(COLOR_TECH_NEON_BLUE) | A_BOLD);
    wattron(ui->inventory_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->inventory_win, y++, x + 2, "  Damage: 50-75");
    wattroff(ui->inventory_win, COLOR_PAIR(COLOR_TECH_CYAN));

    y++;

    // 物品2：能量电池
    wattron(ui->inventory_win, COLOR_PAIR(COLOR_TECH_YELLOW) | A_BOLD);
    mvwprintw(ui->inventory_win, y++, x, "[2] Energy Cell x3");
    wattroff(ui->inventory_win, COLOR_PAIR(COLOR_TECH_YELLOW) | A_BOLD);
    wattron(ui->inventory_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->inventory_win, y++, x + 2, "  Restore 100 Energy");
    wattroff(ui->inventory_win, COLOR_PAIR(COLOR_TECH_CYAN));

    y++;

    // 物品3：纳米机器人
    wattron(ui->inventory_win, COLOR_PAIR(COLOR_TECH_GREEN) | A_BOLD);
    mvwprintw(ui->inventory_win, y++, x, "[3] Nanobots");
    wattroff(ui->inventory_win, COLOR_PAIR(COLOR_TECH_GREEN) | A_BOLD);
    wattron(ui->inventory_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->inventory_win, y++, x + 2, "  Heal 200 HP over time");
    wattroff(ui->inventory_win, COLOR_PAIR(COLOR_TECH_CYAN));

    wrefresh(ui->inventory_win);
    pthread_mutex_unlock(&ui->win_lock);
}

// 绘制动态效果
void ui_draw_dynamic_effects(UI *ui)
{
    if (!ui) {
        return;
    }

    // 更新动画帧
    time_t now = time(NULL);
    if (now - ui->last_animation_update > 0) {
        ui->animation_frame = (ui->animation_frame + 1) % 8;
        ui->last_animation_update = now;
    }

    // 在主窗口角落绘制动态图标
    pthread_mutex_lock(&ui->win_lock);
    
    // 左上角动态图标
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN));
    const char *icons = "▲▶▼◀•✦✧✫";
    mvwaddch(ui->main_win, 0, 0, icons[ui->animation_frame]);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN));
    
    // 右上角动态图标
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_BLUE));
    mvwaddch(ui->main_win, 0, ui->width - 1, icons[ui->animation_frame]);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_BLUE));
    
    // 左下角动态图标
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PURPLE));
    mvwaddch(ui->main_win, ui->height - 1, 0, icons[ui->animation_frame]);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PURPLE));
    
    // 右下角动态图标
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PINK));
    mvwaddch(ui->main_win, ui->height - 1, ui->width - 1, icons[ui->animation_frame]);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PINK));
    
    // 刷新所有窗口
    wrefresh(ui->main_win);
    wrefresh(ui->status_win);
    wrefresh(ui->map_win);
    wrefresh(ui->skills_win);
    wrefresh(ui->quests_win);
    wrefresh(ui->inventory_win);
    wrefresh(ui->chat_win);
    wrefresh(ui->input_win);
    
    pthread_mutex_unlock(&ui->win_lock);
}

// 绘制加载动画
void ui_draw_loading(UI *ui, const char *message)
{
    // 清除主窗口
    pthread_mutex_lock(&ui->win_lock);
    werase(ui->main_win);
    ui_draw_tech_border(ui->main_win, "LOADING");

    // 显示加载消息
    int y = ui->height / 2;
    int x = (ui->width - strlen(message)) / 2;
    mvwprintw(ui->main_win, y, x, "%s", message);

    // 绘制加载动画
    const char *spinner = "/-\\|";
    int i;
    for (i = 0; i < 10; i++) {
        mvwaddch(ui->main_win, y, x + strlen(message) + 2, spinner[i % 4]);
        wrefresh(ui->main_win);
        usleep(200000);
    }

    pthread_mutex_unlock(&ui->win_lock);
}

// 显示登录界面
int ui_show_login(UI *ui, char *username, char *password)
{
    if (!ui) {
        return -1;
    }

    // 清除主窗口
    pthread_mutex_lock(&ui->win_lock);
    werase(ui->main_win);
    ui_draw_tech_border(ui->main_win, "LOGIN");

    // 绘制科技感背景
    ui_draw_tech_background(ui->main_win);

    // 显示动态标题
    char title[] = "████████████████████";
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_BLUE) | A_BOLD | A_BLINK);
    mvwprintw(ui->main_win, 3, (ui->width - strlen(title)) / 2, "%s", title);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_BLUE) | A_BOLD | A_BLINK);

    char subtitle1[] = "██████ TECH RPG ██████";
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
    mvwprintw(ui->main_win, 4, (ui->width - strlen(subtitle1)) / 2, "%s", subtitle1);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);

    char subtitle2[] = "████████████████████";
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PURPLE) | A_BOLD | A_BLINK);
    mvwprintw(ui->main_win, 5, (ui->width - strlen(subtitle2)) / 2, "%s", subtitle2);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PURPLE) | A_BOLD | A_BLINK);

    // 欢迎消息
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->main_win, 7, (ui->width - 40) / 2, "Welcome to the Cybernetic Adventure!");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_CYAN));

    // 绘制科技感登录表单框
    int form_height = 10;
    int form_width = 50;
    int form_y = ui->height / 2 - form_height / 2;
    int form_x = (ui->width - form_width) / 2;

    // 绘制表单背景
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_BLUE));
    for (int y = 0; y < form_height; y++) {
        for (int x = 0; x < form_width; x++) {
            mvwaddch(ui->main_win, form_y + y, form_x + x, ' ');
        }
    }
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_BLUE));

    // 绘制表单边框
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN));
    box(ui->main_win, '║', '═');
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN));

    // 表单标题
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PINK) | A_BOLD);
    mvwprintw(ui->main_win, form_y, form_x + 2, "LOGIN TO CONTINUE");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PINK) | A_BOLD);

    // 绘制登录表单
    int field_y = form_y + 3;
    int field_x = form_x + 5;

    // 用户名字段
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    mvwprintw(ui->main_win, field_y, field_x, "USERNAME > ");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    // 用户名输入框
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
    for (int i = 0; i < 25; i++) {
        mvwaddch(ui->main_win, field_y, field_x + 12 + i, '▒');
    }
    mvwprintw(ui->main_win, field_y, field_x + 12, "%s", username);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);

    // 密码字段
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    mvwprintw(ui->main_win, field_y + 2, field_x, "PASSWORD > ");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    // 密码输入框
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
    for (int i = 0; i < 25; i++) {
        mvwaddch(ui->main_win, field_y + 2, field_x + 12 + i, '▒');
    }
    mvwprintw(ui->main_win, field_y + 2, field_x + 12, "%s", password);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);

    // 显示提示
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->main_win, ui->height - 5, (ui->width - 70) / 2, "Use TAB to switch fields | ENTER to login | ESC to exit | R to register");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_CYAN));

    // 绘制科技感装饰
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_ORANGE));
    for (int i = 0; i < ui->width - 2; i += 5) {
        mvwaddch(ui->main_win, 1, i + 1, '◈');
        mvwaddch(ui->main_win, ui->height - 2, i + 1, '◈');
    }
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_ORANGE));

    // 更新光标位置
    curs_set(1);
    wmove(ui->main_win, field_y, field_x + 12 + strlen(username));
    wrefresh(ui->main_win);
    pthread_mutex_unlock(&ui->win_lock);

    // 获取输入
    int ch;
    int username_len = 0;
    int password_len = 0;
    int input_field = 0; // 0: username, 1: password

    while ((ch = getch()) != KEY_F(1)) {
        pthread_mutex_lock(&ui->win_lock);

        switch (ch) {
            case KEY_ENTER: // 回车键
            case '\n':
            case '\r':
                if (input_field == 1) {
                    pthread_mutex_unlock(&ui->win_lock);
                    return 1; // 登录
                } else {
                    // 切换到密码字段
                    input_field = 1;
                    wmove(ui->main_win, field_y + 2, field_x + 12 + password_len);
                }
                break;
            case 9: // Tab键切换字段（ASCII值9）
                input_field = (input_field + 1) % 2;
                if (input_field == 0) {
                    wmove(ui->main_win, field_y, field_x + 12 + username_len);
                } else {
                    wmove(ui->main_win, field_y + 2, field_x + 12 + password_len);
                }
                break;
            case 'r':
            case 'R':
                // 切换到注册界面
                pthread_mutex_unlock(&ui->win_lock);
                return -2;
            case KEY_BACKSPACE: // 退格键
            case 127:
                if (input_field == 0) {
                    if (username_len > 0) {
                        username[--username_len] = '\0';
                        // 重新绘制输入框
                        wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        for (int i = username_len; i < 25; i++) {
                            mvwaddch(ui->main_win, field_y, field_x + 12 + i, '▒');
                        }
                        mvwprintw(ui->main_win, field_y, field_x + 12, "%s", username);
                        wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        wmove(ui->main_win, field_y, field_x + 12 + username_len);
                    }
                } else {
                    if (password_len > 0) {
                        password[--password_len] = '\0';
                        // 重新绘制输入框
                        wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        for (int i = password_len; i < 25; i++) {
                            mvwaddch(ui->main_win, field_y + 2, field_x + 12 + i, '▒');
                        }
                        mvwprintw(ui->main_win, field_y + 2, field_x + 12, "%s", password);
                        wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        wmove(ui->main_win, field_y + 2, field_x + 12 + password_len);
                    }
                }
                break;
            case 27: // ESC键退出
                pthread_mutex_unlock(&ui->win_lock);
                return 0;
            default:
                if (isprint(ch)) {
                    if (input_field == 0) {
                        if (username_len < MAX_USERNAME_LEN - 1) {
                            username[username_len++] = ch;
                            username[username_len] = '\0';
                            wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                            mvwaddch(ui->main_win, field_y, field_x + 12 + username_len - 1, ch);
                            wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        }
                    } else {
                        if (password_len < MAX_PASSWORD_LEN - 1) {
                            password[password_len++] = ch;
                            password[password_len] = '\0';
                            wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                            mvwaddch(ui->main_win, field_y + 2, field_x + 12 + password_len - 1, '*');
                            wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        }
                    }
                }
                break;
        }

        wrefresh(ui->main_win);
        pthread_mutex_unlock(&ui->win_lock);
    }

    return -1;
}

// 更新状态窗口
void ui_update_status(UI *ui)
{
    if (!ui || !ui->status_win) {
        return;
    }

    pthread_mutex_lock(&ui->win_lock);

    // 清除状态窗口内容
    werase(ui->status_win);
    ui_draw_tech_border(ui->status_win, "STATUS");

    // 显示玩家信息
    wattron(ui->status_win, COLOR_PAIR(COLOR_TECH_GREEN));
    mvwprintw(ui->status_win, 2, 2, "Player: %s", ui->client->nickname);
    mvwprintw(ui->status_win, 3, 2, "Level: %d", 1); // 暂时显示等级1
    mvwprintw(ui->status_win, 4, 2, "Health: %d/%d", 100, 100); // 暂时显示满血
    mvwprintw(ui->status_win, 5, 2, "Mana: %d/%d", 100, 100); // 暂时显示满蓝
    mvwprintw(ui->status_win, 6, 2, "Attack: %d", 15); // 暂时显示攻击力15
    mvwprintw(ui->status_win, 7, 2, "Defense: %d", 10); // 暂时显示防御力10
    wattroff(ui->status_win, COLOR_PAIR(COLOR_TECH_GREEN));

    wrefresh(ui->status_win);
    pthread_mutex_unlock(&ui->win_lock);
}

// 显示注册界面
int ui_show_register(UI *ui, char *_username, char *_password, char *_nickname)
{
    if (!ui) {
        return -1;
    }

    // 清除主窗口
    pthread_mutex_lock(&ui->win_lock);
    werase(ui->main_win);
    ui_draw_tech_border(ui->main_win, "REGISTER");

    // 绘制科技感背景
    ui_draw_tech_background(ui->main_win);

    // 显示动态标题
    char title[] = "████████████████████";
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_BLUE) | A_BOLD | A_BLINK);
    mvwprintw(ui->main_win, 3, (ui->width - strlen(title)) / 2, "%s", title);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_BLUE) | A_BOLD | A_BLINK);

    char subtitle1[] = "██████ TECH RPG ██████";
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
    mvwprintw(ui->main_win, 4, (ui->width - strlen(subtitle1)) / 2, "%s", subtitle1);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);

    char subtitle2[] = "████████████████████";
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PURPLE) | A_BOLD | A_BLINK);
    mvwprintw(ui->main_win, 5, (ui->width - strlen(subtitle2)) / 2, "%s", subtitle2);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PURPLE) | A_BOLD | A_BLINK);

    // 欢迎消息
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->main_win, 7, (ui->width - 50) / 2, "Create a new account to start your adventure!");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_CYAN));

    // 绘制科技感注册表单框
    int form_height = 14;
    int form_width = 50;
    int form_y = ui->height / 2 - form_height / 2;
    int form_x = (ui->width - form_width) / 2;

    // 绘制表单背景
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_BLUE));
    for (int y = 0; y < form_height; y++) {
        for (int x = 0; x < form_width; x++) {
            mvwaddch(ui->main_win, form_y + y, form_x + x, ' ');
        }
    }
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_BLUE));

    // 绘制表单边框
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN));
    box(ui->main_win, '║', '═');
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN));

    // 表单标题
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PINK) | A_BOLD);
    mvwprintw(ui->main_win, form_y, form_x + 2, "CREATE ACCOUNT");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_PINK) | A_BOLD);

    // 绘制注册表单
    int field_y = form_y + 3;
    int field_x = form_x + 5;

    // 用户名字段
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    mvwprintw(ui->main_win, field_y, field_x, "USERNAME > ");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    // 用户名输入框
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
    for (int i = 0; i < 25; i++) {
        mvwaddch(ui->main_win, field_y, field_x + 12 + i, '▒');
    }
    mvwprintw(ui->main_win, field_y, field_x + 12, "%s", _username);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);

    // 密码字段
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    mvwprintw(ui->main_win, field_y + 2, field_x, "PASSWORD > ");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    // 密码输入框
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
    for (int i = 0; i < 25; i++) {
        mvwaddch(ui->main_win, field_y + 2, field_x + 12 + i, '▒');
    }
    mvwprintw(ui->main_win, field_y + 2, field_x + 12, "%s", _password);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);

    // 昵称字段
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    mvwprintw(ui->main_win, field_y + 4, field_x, "NICKNAME > ");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    // 昵称输入框
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
    for (int i = 0; i < 25; i++) {
        mvwaddch(ui->main_win, field_y + 4, field_x + 12 + i, '▒');
    }
    mvwprintw(ui->main_win, field_y + 4, field_x + 12, "%s", _nickname);
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);

    // 显示提示
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_CYAN));
    mvwprintw(ui->main_win, ui->height - 5, (ui->width - 80) / 2, "Use TAB to switch fields | ENTER to register | ESC to exit | L to login");
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_CYAN));

    // 绘制科技感装饰
    wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_ORANGE));
    for (int i = 0; i < ui->width - 2; i += 5) {
        mvwaddch(ui->main_win, 1, i + 1, '◈');
        mvwaddch(ui->main_win, ui->height - 2, i + 1, '◈');
    }
    wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_ORANGE));

    // 更新光标位置
    curs_set(1);
    wmove(ui->main_win, field_y, field_x + 12 + strlen(_username));
    wrefresh(ui->main_win);
    pthread_mutex_unlock(&ui->win_lock);

    // 获取输入
    int ch;
    int username_len = 0;
    int password_len = 0;
    int nickname_len = 0;
    int input_field = 0; // 0: username, 1: password, 2: nickname

    while ((ch = getch()) != KEY_F(1)) {
        pthread_mutex_lock(&ui->win_lock);

        switch (ch) {
            case KEY_ENTER: // 回车键
            case '\n':
            case '\r':
                if (input_field == 2) {
                    pthread_mutex_unlock(&ui->win_lock);
                    return 1; // 注册
                } else {
                    // 切换到下一个字段
                    input_field++;
                    if (input_field == 1) {
                        wmove(ui->main_win, field_y + 2, field_x + 12 + password_len);
                    } else if (input_field == 2) {
                        wmove(ui->main_win, field_y + 4, field_x + 12 + nickname_len);
                    }
                }
                break;
            case 9: // Tab键切换字段（ASCII值9）
                input_field = (input_field + 1) % 3;
                if (input_field == 0) {
                    wmove(ui->main_win, field_y, field_x + 12 + username_len);
                } else if (input_field == 1) {
                    wmove(ui->main_win, field_y + 2, field_x + 12 + password_len);
                } else {
                    wmove(ui->main_win, field_y + 4, field_x + 12 + nickname_len);
                }
                break;
            case 'l':
            case 'L':
                // 切换到登录界面
                pthread_mutex_unlock(&ui->win_lock);
                return -2;
            case KEY_BACKSPACE: // 退格键
            case 127:
                if (input_field == 0) {
                    if (username_len > 0) {
                        _username[--username_len] = '\0';
                        // 重新绘制输入框
                        wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        for (int i = username_len; i < 25; i++) {
                            mvwaddch(ui->main_win, field_y, field_x + 12 + i, '▒');
                        }
                        mvwprintw(ui->main_win, field_y, field_x + 12, "%s", _username);
                        wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        wmove(ui->main_win, field_y, field_x + 12 + username_len);
                    }
                } else if (input_field == 1) {
                    if (password_len > 0) {
                        _password[--password_len] = '\0';
                        // 重新绘制输入框
                        wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        for (int i = password_len; i < 25; i++) {
                            mvwaddch(ui->main_win, field_y + 2, field_x + 12 + i, '▒');
                        }
                        mvwprintw(ui->main_win, field_y + 2, field_x + 12, "%s", _password);
                        wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        wmove(ui->main_win, field_y + 2, field_x + 12 + password_len);
                    }
                } else {
                    if (nickname_len > 0) {
                        _nickname[--nickname_len] = '\0';
                        // 重新绘制输入框
                        wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        for (int i = nickname_len; i < 25; i++) {
                            mvwaddch(ui->main_win, field_y + 4, field_x + 12 + i, '▒');
                        }
                        mvwprintw(ui->main_win, field_y + 4, field_x + 12, "%s", _nickname);
                        wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        wmove(ui->main_win, field_y + 4, field_x + 12 + nickname_len);
                    }
                }
                break;
            case 27: // ESC键退出
                pthread_mutex_unlock(&ui->win_lock);
                return 0;
            default:
                if (isprint(ch)) {
                    if (input_field == 0) {
                        if (username_len < MAX_USERNAME_LEN - 1) {
                            _username[username_len++] = ch;
                            _username[username_len] = '\0';
                            wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                            mvwaddch(ui->main_win, field_y, field_x + 12 + username_len - 1, ch);
                            wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        }
                    } else if (input_field == 1) {
                        if (password_len < MAX_PASSWORD_LEN - 1) {
                            _password[password_len++] = ch;
                            _password[password_len] = '\0';
                            wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                            mvwaddch(ui->main_win, field_y + 2, field_x + 12 + password_len - 1, '*');
                            wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        }
                    } else {
                        if (nickname_len < MAX_NICKNAME_LEN - 1) {
                            _nickname[nickname_len++] = ch;
                            _nickname[nickname_len] = '\0';
                            wattron(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                            mvwaddch(ui->main_win, field_y + 4, field_x + 12 + nickname_len - 1, ch);
                            wattroff(ui->main_win, COLOR_PAIR(COLOR_TECH_NEON_GREEN) | A_BOLD);
                        }
                    }
                }
                break;
        }

        wrefresh(ui->main_win);
        pthread_mutex_unlock(&ui->win_lock);
    }

    return -1;
}

// 显示主游戏界面
void ui_show_main(UI *ui)
{
    if (!ui) {
        return;
    }

    pthread_mutex_lock(&ui->win_lock);

    // 清除主窗口
    werase(ui->main_win);
    ui_draw_tech_border(ui->main_win, "TECH RPG GAME");

    // 绘制科技感背景
    ui_draw_tech_background(ui->main_win);

    // 创建状态窗口 (左上)
    int status_height = 12;
    int status_width = 30;
    ui->status_win = newwin(status_height, status_width, 1, 1);
    ui_draw_tech_border(ui->status_win, "STATUS");

    // 创建地图窗口 (右上)
    int map_height = 12;
    int map_width = ui->width - status_width - 8;
    ui->map_win = newwin(map_height, map_width, 1, status_width + 2);
    ui_draw_tech_border(ui->map_win, "MAP");

    // 创建技能窗口 (左中)
    int skills_height = 12;
    ui->skills_win = newwin(skills_height, status_width, status_height + 2, 1);
    ui_draw_tech_border(ui->skills_win, "SKILLS");

    // 创建任务窗口 (右中)
    int quests_width = ui->width - status_width - 8;
    int quests_height = (ui->height - status_height - map_height - 12) / 2;
    ui->quests_win = newwin(quests_height, quests_width, status_height + 2, status_width + 2);
    ui_draw_tech_border(ui->quests_win, "QUESTS");

    // 创建背包窗口 (左下)
    int inventory_height = ui->height - status_height - skills_height - 9;
    ui->inventory_win = newwin(inventory_height, status_width, status_height + skills_height + 3, 1);
    ui_draw_tech_border(ui->inventory_win, "INVENTORY");

    // 创建聊天窗口 (右下)
    int chat_height = ui->height - status_height - map_height - quests_height - 9;
    int chat_width = ui->width - status_width - 8;
    ui->chat_win = newwin(chat_height, chat_width, status_height + quests_height + 3, status_width + 2);
    ui_draw_tech_border(ui->chat_win, "CHAT");

    // 创建输入窗口
    ui->input_win = newwin(3, ui->width - 2, ui->height - 4, 1);
    ui_draw_tech_border(ui->input_win, "INPUT");

    // 更新各窗口内容
    ui_update_status(ui);
    ui_update_map(ui);
    ui_update_skills(ui);
    ui_update_quests(ui);
    ui_update_inventory(ui);

    // 显示欢迎消息
    ui_add_chat_message(ui, "SYSTEM", "Welcome to Tech RPG Game! Type 'help' for commands.");
    ui_add_chat_message(ui, "SYSTEM", "Use arrow keys to move, type 'attack' to fight enemies.");
    ui_add_chat_message(ui, "SYSTEM", "Type 'skills' to view skills, 'quests' to view quests, 'inventory' to manage items.");

    wrefresh(ui->main_win);
    pthread_mutex_unlock(&ui->win_lock);
}

// 添加聊天消息
void ui_add_chat_message(UI *ui, const char *sender, const char *message)
{
    if (!ui || !ui->chat_win) {
        return;
    }

    pthread_mutex_lock(&ui->win_lock);

    // 获取聊天窗口大小
    int height, width;
    getmaxyx(ui->chat_win, height, width);
    (void)width; // 避免未使用变量警告

    // 滚动聊天窗口
    scroll(ui->chat_win);

    // 显示聊天消息
    if (strcmp(sender, "SYSTEM") == 0) {
        wattron(ui->chat_win, COLOR_PAIR(COLOR_TECH_YELLOW));
    } else {
        wattron(ui->chat_win, COLOR_PAIR(COLOR_TECH_CYAN));
    }

    mvwprintw(ui->chat_win, height - 2, 2, "[%s] %s", sender, message);
    wattroff(ui->chat_win, COLOR_PAIR(COLOR_TECH_CYAN));
    wattroff(ui->chat_win, COLOR_PAIR(COLOR_TECH_YELLOW));

    wrefresh(ui->chat_win);
    pthread_mutex_unlock(&ui->win_lock);
}

// 获取用户输入
int ui_get_input(UI *ui, char *buffer, int max_len)
{
    if (!ui || !ui->input_win) {
        return -1;
    }

    pthread_mutex_lock(&ui->win_lock);

    // 清除输入窗口内容
    mvwprintw(ui->input_win, 1, 2, "%*s", ui->width - 6, "");
    wmove(ui->input_win, 1, 2);
    wrefresh(ui->input_win);

    pthread_mutex_unlock(&ui->win_lock);

    // 获取输入
    echo();
    wgetnstr(ui->input_win, buffer, max_len - 1);
    noecho();

    return strlen(buffer);
}
