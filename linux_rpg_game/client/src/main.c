#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include "client.h"
#include "ui.h"

Client *g_client = NULL;
UI *g_ui = NULL;

// 信号处理函数
void handle_signal(int sig)
{
    printf("Received signal %d, shutting down client...\n", sig);
    if (g_ui) {
        ui_destroy(g_ui);
        g_ui = NULL;
    }
    if (g_client) {
        client_destroy(g_client);
        g_client = NULL;
    }
    exit(0);
}

int main(int argc, char *argv[])
{
    char server_ip[32] = "127.0.0.1";
    int server_port = 8888;
    char username[MAX_USERNAME_LEN] = {0};
    char password[MAX_PASSWORD_LEN] = {0};

    // 解析命令行参数
    if (argc > 1) {
        strcpy(server_ip, argv[1]);
    }
    if (argc > 2) {
        server_port = atoi(argv[2]);
    }

    // 注册信号处理函数
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    // 创建客户端
    g_client = client_create(server_ip, server_port);
    if (!g_client) {
        fprintf(stderr, "Failed to create client\n");
        return 1;
    }

    // 创建UI
    g_ui = ui_create(g_client);
    if (!g_ui) {
        fprintf(stderr, "Failed to create UI\n");
        client_destroy(g_client);
        return 1;
    }

    // 初始化UI
    ui_init(g_ui);

    // 主界面选择：登录或注册
    int main_result;
    int show_login = 1;
    char nickname[MAX_NICKNAME_LEN] = {0};
    
    while (1) {
        if (show_login) {
            // 显示登录界面
            main_result = ui_show_login(g_ui, username, password);
            if (main_result == 1) {
                // 登录
                break;
            } else if (main_result == -1) {
                // 退出
                ui_destroy(g_ui);
                client_destroy(g_client);
                return 0;
            } else {
                // 切换到注册界面
                show_login = 0;
                continue;
            }
        } else {
            // 显示注册界面
            main_result = ui_show_register(g_ui, username, password, nickname);
            if (main_result == 1) {
                // 注册
                break;
            } else if (main_result == -1) {
                // 退出
                ui_destroy(g_ui);
                client_destroy(g_client);
                return 0;
            } else if (main_result == -2) {
                // 切换到登录界面
                show_login = 1;
                continue;
            }
        }
    }

    // 连接服务器
    ui_draw_loading(g_ui, "Connecting to server...");
    if (client_connect(g_client) < 0) {
        fprintf(stderr, "Failed to connect to server\n");
        ui_destroy(g_ui);
        client_destroy(g_client);
        return 1;
    }

    if (show_login) {
        // 登录
        ui_draw_loading(g_ui, "Logging in...");
        if (client_login(g_client, username, password) < 0) {
            fprintf(stderr, "Failed to login\n");
            client_disconnect(g_client);
            ui_destroy(g_ui);
            client_destroy(g_client);
            return 1;
        }
    } else {
        // 注册
        ui_draw_loading(g_ui, "Registering...");
        if (client_register(g_client, username, password, nickname) < 0) {
            fprintf(stderr, "Failed to register\n");
            client_disconnect(g_client);
            ui_destroy(g_ui);
            client_destroy(g_client);
            return 1;
        }
        
        // 注册成功后自动登录
        ui_draw_loading(g_ui, "Logging in...");
        if (client_login(g_client, username, password) < 0) {
            fprintf(stderr, "Failed to login after register\n");
            client_disconnect(g_client);
            ui_destroy(g_ui);
            client_destroy(g_client);
            return 1;
        }
    }

    // 显示主游戏界面
    ui_show_main(g_ui);

    // 主游戏循环
    char input[256];
    while (1) {
        // 获取用户输入
        if (ui_get_input(g_ui, input, sizeof(input)) > 0) {
            // 处理用户命令
            if (strcmp(input, "quit") == 0 || strcmp(input, "exit") == 0) {
                break;
            } else if (strcmp(input, "help") == 0) {
                ui_add_chat_message(g_ui, "SYSTEM", "=== AVAILABLE COMMANDS ===");
                ui_add_chat_message(g_ui, "SYSTEM", "move <direction> - Move in N/S/E/W direction");
                ui_add_chat_message(g_ui, "SYSTEM", "attack <target> - Attack an enemy");
                ui_add_chat_message(g_ui, "SYSTEM", "skills - View your skills");
                ui_add_chat_message(g_ui, "SYSTEM", "use <skill> - Use a skill");
                ui_add_chat_message(g_ui, "SYSTEM", "inventory - View your items");
                ui_add_chat_message(g_ui, "SYSTEM", "equip <item> - Equip an item");
                ui_add_chat_message(g_ui, "SYSTEM", "unequip <item> - Unequip an item");
                ui_add_chat_message(g_ui, "SYSTEM", "quests - View your quests");
                ui_add_chat_message(g_ui, "SYSTEM", "accept <quest> - Accept a quest");
                ui_add_chat_message(g_ui, "SYSTEM", "complete <quest> - Complete a quest");
                ui_add_chat_message(g_ui, "SYSTEM", "explore - Explore the area");
                ui_add_chat_message(g_ui, "SYSTEM", "chat <message> - Send chat message");
                ui_add_chat_message(g_ui, "SYSTEM", "status - View character status");
                ui_add_chat_message(g_ui, "SYSTEM", "help - Show this help");
            } else if (strncmp(input, "chat ", 5) == 0) {
                // 发送聊天消息
                ChatMessage chat_msg;
                chat_msg.sender_id = g_client->user_id;
                strcpy(chat_msg.sender_name, g_client->nickname);
                strcpy(chat_msg.content, input + 5);
                client_send_message(g_client, MSG_CHAT, &chat_msg, sizeof(chat_msg));
            } else {
                // 发送游戏命令
                GameCommand cmd;
                cmd.user_id = g_client->user_id;
                strcpy(cmd.command, input);
                client_send_message(g_client, MSG_GAME_COMMAND, &cmd, sizeof(cmd));
            }
        }
    }

    // 清理资源
    ui_destroy(g_ui);
    client_destroy(g_client);

    return 0;
}
