#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define BUF_SIZE 1024

// 全局变量（替换只读常量，避免内存写入错误）
char SERVER_IP[16] = "127.0.0.1";
int sock_fd;

// 函数声明（解决"implicit declaration"警告，避免栈异常）
void enter_room_ui();
void view_character_ui();
void game_main_ui();
int connect_to_server(char *ip, int port);
void send_data(char *data);
char *recv_data();
void register_ui();
void login_ui();
void main_ui(int port);

// 连接服务器
int connect_to_server(char *ip, int port) {
    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        printw("Socket creation failed!\n");
        refresh();
        sleep(2);
        return -1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) <= 0) {
        printw("Invalid server IP!\n");
        refresh();
        sleep(2);
        return -1;
    }

    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printw("Connect to server failed!\n");
        refresh();
        sleep(2);
        return -1;
    }
    return 0;
}

// 发送数据到服务器
void send_data(char *data) {
    if (sock_fd <= 0) return; // 防止空socket写入
    write(sock_fd, data, strlen(data));
}

// 接收服务器数据
char *recv_data() {
    static char buf[BUF_SIZE]; // 静态数组，避免栈销毁
    memset(buf, 0, BUF_SIZE);
    if (sock_fd <= 0) return buf;
    read(sock_fd, buf, BUF_SIZE-1);
    return buf;
}

// 注册界面
void register_ui() {
    char username[32] = {0}, password[32] = {0}, confirm_pwd[32] = {0};
    clear();
    printw("===== Register =====\n");
    printw("Enter Username：");
    refresh();
    getstr(username);
    printw("Enter Password：");
    refresh();
    getstr(password);
    printw("Confirm Password：");
    refresh();
    getstr(confirm_pwd);

    if (strcmp(password, confirm_pwd) != 0) {
        printw("Passwords do not match!\n");
        refresh();
        sleep(2);
        return;
    }

    // 发送注册请求
    char req[BUF_SIZE] = {0};
    snprintf(req, BUF_SIZE, "register:%s:%s", username, password);
    send_data(req);

    // 接收结果
    char *res = recv_data();
    clear();
    if (strcmp(res, "register_success") == 0) {
        printw("Register Success! Press any key to return...\n");
    } else {
        printw("Register Failed: Username already exists!\n");
    }
    refresh();
    getch();
}

// 登录界面
void login_ui() {
    char username[32] = {0}, password[32] = {0};
    clear();
    printw("===== Login =====\n");
    printw("Enter Username：");
    refresh();
    getstr(username);
    printw("Enter Password：");
    refresh();
    getstr(password);

    // 发送登录请求
    char req[BUF_SIZE] = {0};
    snprintf(req, BUF_SIZE, "login:%s:%s", username, password);
    send_data(req);

    // 接收结果
    char *res = recv_data();
    clear();
    if (strcmp(res, "login_success") == 0) {
        printw("Login Success! Entering game...\n");
        refresh();
        sleep(2);
        game_main_ui(); // 调用前已声明，无栈异常
    } else {
        printw("Login Failed: Wrong username or password!\n");
        refresh();
        getch();
    }
}

// 进入房间界面
void enter_room_ui() {
    char room_id[16] = {0};
    clear();
    printw("===== Enter Room =====\n");
    printw("Enter Room ID：");
    refresh();
    getstr(room_id);

    // 发送进房间请求
    char req[BUF_SIZE] = {0};
    snprintf(req, BUF_SIZE, "enter_room:%s", room_id);
    send_data(req);

    char *res = recv_data();
    clear();
    if (strcmp(res, "room_success") == 0) {
        printw("Entered room successfully!\n");
    } else {
        printw("Room does not exist!\n");
    }
    refresh();
    getch();
}

// 查看角色界面
void view_character_ui() {
    clear();
    printw("===== Character Info =====\n");
    printw("Character Name：Test Player\n");
    printw("Level：1\n");
    printw("HP：100\n");
    printw("MP：50\n");
    printw("Press any key to return...\n");
    refresh();
    getch();
}

// 游戏主界面
void game_main_ui() {
    int choice;
    while (1) {
        clear();
        printw("===== RPG Game Main Menu =====\n");
        printw("1. Enter Room\n");
        printw("2. View Character\n");
        printw("3. Exit Game\n");
        printw("Enter Command (1-3)：");
        refresh();
        scanw("%d", &choice);

        switch (choice) {
            case 1:
                enter_room_ui();
                break;
            case 2:
                view_character_ui();
                break;
            case 3:
                clear();
                printw("Exit Game! Goodbye!\n");
                refresh();
                sleep(1);
                close(sock_fd);
                endwin(); // 正确释放ncurses资源
                exit(0);
            default:
                printw("Invalid command! Press any key to retry...\n");
                refresh();
                getch();
                break;
        }
    }
}

// 客户端主界面
void main_ui(int port) {
    int choice;
    // 连接服务器
    if (connect_to_server(SERVER_IP, port) < 0) {
        endwin();
        exit(1);
    }

    while (1) {
        clear();
        printw("===== RPG Game Client =====\n");
        printw("1. Login\n");
        printw("2. Register\n");
        printw("3. Exit\n");
        printw("Please select (1-3)：");
        refresh();
        scanw("%d", &choice);

        switch (choice) {
            case 1:
                login_ui();
                break;
            case 2:
                register_ui();
                break;
            case 3:
                clear();
                printw("Exit Client! Goodbye!\n");
                refresh();
                sleep(1);
                close(sock_fd);
                endwin(); // 正确释放ncurses资源
                exit(0);
            default:
                printw("Invalid choice! Press any key to retry...\n");
                refresh();
                getch();
                break;
        }
    }
}

// 主函数（修复内存写入错误）
int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <server_ip> <port>\n", argv[0]);
        return 1;
    }

    // 安全修改服务器IP（替换只读常量，避免段错误）
    strncpy(SERVER_IP, argv[1], sizeof(SERVER_IP)-1);
    SERVER_IP[sizeof(SERVER_IP)-1] = '\0'; // 确保字符串结束符
    int port = atoi(argv[2]);

    // 规范初始化ncurses（避免终端资源异常）
    initscr();
    if (LINES < 10 || COLS < 30) { // 检查终端大小，避免渲染崩溃
        endwin();
        printf("Terminal too small! Need at least 30x10.\n");
        return 1;
    }
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    refresh();

    // 运行主界面
    main_ui(port);

    // 兜底清理（防止异常退出时资源泄漏）
    endwin();
    return 0;
}