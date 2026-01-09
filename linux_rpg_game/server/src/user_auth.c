#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <arpa/inet.h>

// ===================== 第一步：解决协议粘包 → 定义带包头的协议 =====================
// 小白解释：粘包是因为TCP是流式数据，没有边界，包头用来标记数据长度
#define MAX_USERNAME 32
#define MAX_PASSWORD 32
#define MSG_TYPE_LOGIN 1   // 登录请求
#define MSG_TYPE_REG 2    // 注册请求
#define MSG_TYPE_ENTER 3  // 进入游戏指令

// 协议包头（固定长度，解决粘包）
typedef struct {
    int msg_type;   // 消息类型：1=登录 2=注册 3=进入游戏
    int data_len;   // 数据体长度（字节）
} MsgHeader;

// 登录/注册数据体
typedef struct {
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
    int client_fd;  // 客户端套接字（用于回发结果）
} UserData;

// ===================== 第二步：解决并发写冲突 → 全局文件锁 =====================
// 小白解释：多客户端同时写用户文件时，加锁避免数据错乱
pthread_mutex_t user_file_lock = PTHREAD_MUTEX_INITIALIZER;

// ===================== 核心函数：注册处理 =====================
void handle_register(UserData *data) {
    FILE *fp = NULL;
    char buf[128] = {0};
    char read_user[32] = {0};
    char read_pwd[32] = {0};
    int exist = 0;

    // 1. 加锁（解决并发写冲突）
    pthread_mutex_lock(&user_file_lock);

    // 2. 检查用户名是否已存在
    fp = fopen("user_info.txt", "r+");
    if (fp == NULL) {
        // 文件不存在则创建
        fp = fopen("user_info.txt", "w+");
        if (fp == NULL) {
            fprintf(stderr, "[认证] 错误：创建用户文件失败！\n");
            pthread_mutex_unlock(&user_file_lock);
            send(data->client_fd, "REG_FAIL:文件创建失败", 20, 0);
            return;
        }
    }

    // 3. 遍历文件检查重复
    while (fgets(buf, sizeof(buf), fp) != NULL) {
        sscanf(buf, "%s %s", read_user, read_pwd);
        if (strcmp(read_user, data->username) == 0) {
            exist = 1;
            break;
        }
    }

    // 4. 用户名已存在
    if (exist) {
        fprintf(stderr, "[认证] 提示：用户名%s已存在！\n", data->username);
        send(data->client_fd, "REG_FAIL:用户名已存在", 18, 0);
        fclose(fp);
        pthread_mutex_unlock(&user_file_lock);
        return;
    }

    // 5. 写入新用户（格式：用户名 密码）
    fprintf(fp, "%s %s\n", data->username, data->password);
    fclose(fp);

    // 6. 解锁
    pthread_mutex_unlock(&user_file_lock);

    // 7. 回发注册成功
    fprintf(stdout, "[认证] 成功：用户%s注册完成！\n", data->username);
    send(data->client_fd, "REG_SUCCESS", 10, 0);
}

// ===================== 核心函数：登录处理 =====================
void handle_login(UserData *data) {
    FILE *fp = NULL;
    char buf[128] = {0};
    char read_user[32] = {0};
    char read_pwd[32] = {0};
    int login_ok = 0;

    // 1. 检查文件是否存在
    fp = fopen("user_info.txt", "r");
    if (fp == NULL) {
        fprintf(stderr, "[认证] 错误：用户文件不存在！\n");
        send(data->client_fd, "LOGIN_FAIL:用户文件不存在", 22, 0);
        return;
    }

    // 2. 遍历文件验证用户名密码
    while (fgets(buf, sizeof(buf), fp) != NULL) {
        sscanf(buf, "%s %s", read_user, read_pwd);
        if (strcmp(read_user, data->username) == 0 && strcmp(read_pwd, data->password) == 0) {
            login_ok = 1;
            break;
        }
    }
    fclose(fp);

    // 3. 登录结果处理
    if (login_ok) {
        fprintf(stdout, "[认证] 成功：用户%s登录！\n", data->username);
        // 登录成功 → 发送"进入游戏"指令（解决状态流转问题）
        send(data->client_fd, "LOGIN_SUCCESS:可进入游戏", 20, 0);

        // 主动发送"进入游戏"指令（触发客户端界面切换）
        MsgHeader enter_header = {MSG_TYPE_ENTER, 0};
        send(data->client_fd, &enter_header, sizeof(MsgHeader), 0);
    } else {
        fprintf(stderr, "[认证] 失败：用户%s密码错误或不存在！\n", data->username);
        send(data->client_fd, "LOGIN_FAIL:用户名或密码错误", 24, 0);
    }
}

// ===================== 核心函数：解析客户端数据（解决粘包） =====================
void parse_client_data(int client_fd) {
    MsgHeader header;
    UserData *user_data = NULL;
    int recv_len = 0;

    // 1. 先读包头（固定长度，解决粘包）
    recv_len = recv(client_fd, &header, sizeof(MsgHeader), MSG_WAITALL);
    if (recv_len != sizeof(MsgHeader)) {
        fprintf(stderr, "[协议] 错误：包头解析失败，长度=%d\n", recv_len);
        close(client_fd);
        return;
    }

    // 2. 再读数据体（根据包头的data_len读取，避免粘包）
    if (header.data_len > 0) {
        user_data = (UserData *)malloc(header.data_len);
        if (user_data == NULL) {
            fprintf(stderr, "[协议] 错误：分配数据体内存失败！\n");
            close(client_fd);
            return;
        }
        recv_len = recv(client_fd, user_data, header.data_len, MSG_WAITALL);
        if (recv_len != header.data_len) {
            fprintf(stderr, "[协议] 错误：数据体解析失败，长度=%d\n", recv_len);
            free(user_data);
            close(client_fd);
            return;
        }
        user_data->client_fd = client_fd;  // 绑定客户端fd
    }

    // 3. 根据消息类型处理
    switch (header.msg_type) {
        case MSG_TYPE_REG:
            handle_register(user_data);
            break;
        case MSG_TYPE_LOGIN:
            handle_login(user_data);
            break;
        case MSG_TYPE_ENTER:
            // 客户端收到"进入游戏"指令后，发送该类型，服务器响应
            send(client_fd, "ENTER_GAME:切换到游戏界面", 22, 0);
            break;
        default:
            fprintf(stderr, "[协议] 错误：未知消息类型=%d\n", header.msg_type);
            send(client_fd, "ERROR:未知指令", 12, 0);
            break;
    }

    // 4. 释放内存
    if (user_data != NULL) {
        free(user_data);
    }
}

// ===================== 辅助函数：初始化用户文件锁 =====================
void user_auth_init() {
    // 初始化文件锁（确保多线程安全）
    pthread_mutex_init(&user_file_lock, NULL);
    printf("[认证模块] 初始化完成，文件锁已创建\n");
}

// ===================== 辅助函数：销毁用户文件锁 =====================
void user_auth_destroy() {
    pthread_mutex_destroy(&user_file_lock);
    printf("[认证模块] 销毁完成，文件锁已释放\n");
}