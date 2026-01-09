#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#define TEST_CLIENT_COUNT 1000  // 测试客户端数
#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 8888

// 统计变量
int success_count = 0;
int fail_count = 0;
pthread_mutex_t stat_lock = PTHREAD_MUTEX_INITIALIZER;

// 单个客户端测试函数
void *test_client(void *arg) {
    int client_id = *(int *)arg;
    free(arg);

    // 创建套接字
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        pthread_mutex_lock(&stat_lock);
        fail_count++;
        pthread_mutex_unlock(&stat_lock);
        return NULL;
    }

    // 连接服务器
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);
    server_addr.sin_port = htons(SERVER_PORT);

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        pthread_mutex_lock(&stat_lock);
        fail_count++;
        pthread_mutex_unlock(&stat_lock);
        close(sock);
        return NULL;
    }

    // 发送登录请求（测试数据）
    char username[32] = {0};
    sprintf(username, "test_user_%d", client_id);
    char send_buf[128] = {0};
    sprintf(send_buf, "LOGIN:%s:123456", username);
    send(sock, send_buf, strlen(send_buf), 0);

    // 接收响应
    char recv_buf[128] = {0};
    recv(sock, recv_buf, sizeof(recv_buf), 0);

    pthread_mutex_lock(&stat_lock);
    success_count++;
    pthread_mutex_unlock(&stat_lock);

    close(sock);
    return NULL;
}

int main() {
    pthread_t threads[TEST_CLIENT_COUNT];
    int start_time = time(NULL);

    // 创建测试线程
    for (int i = 0; i < TEST_CLIENT_COUNT; i++) {
        int *id = (int *)malloc(sizeof(int));
        *id = i;
        pthread_create(&threads[i], NULL, test_client, id);
        // 避免瞬间创建太多连接，轻微延迟
        usleep(1000);
    }

    // 等待所有线程完成
    for (int i = 0; i < TEST_CLIENT_COUNT; i++) {
        pthread_join(threads[i], NULL);
    }

    // 输出测试结果
    int end_time = time(NULL);
    int total_time = end_time - start_time;
    printf("===== 压力测试结果 =====\n");
    printf("总测试客户端数：%d\n", TEST_CLIENT_COUNT);
    printf("成功连接数：%d\n", success_count);
    printf("失败连接数：%d\n", fail_count);
    printf("总耗时：%d秒\n", total_time);
    printf("QPS（每秒请求数）：%.2f\n", (float)success_count / total_time);

    pthread_mutex_destroy(&stat_lock);
    return 0;
}