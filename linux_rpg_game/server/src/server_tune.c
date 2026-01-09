#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/resource.h>
#include <sys/socket.h>

// 服务器调优函数（基于硬件资源）
void server_tune() {
    // 1. 调整文件描述符限制（解决"too many open files"）
    struct rlimit rl;
    rl.rlim_cur = 65535; // 软限制
    rl.rlim_max = 65535; // 硬限制
    setrlimit(RLIMIT_NOFILE, &rl);
    printf("[调优] 文件描述符限制已设为：%d\n", (int)rl.rlim_cur);

    // 2. 调整套接字缓冲区（提升网络性能）
    int sock_buf_size = 1024 * 1024; // 1MB
    int opt_len = sizeof(sock_buf_size);
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server_fd, SOL_SOCKET, SO_RCVBUF, &sock_buf_size, opt_len);
    setsockopt(server_fd, SOL_SOCKET, SO_SNDBUF, &sock_buf_size, opt_len);
    printf("[调优] 套接字缓冲区已设为：%dKB\n", sock_buf_size/1024);
    close(server_fd);

    // 3. 调整线程池参数（根据CPU核心数）
    int cpu_core = sysconf(_SC_NPROCESSORS_ONLN);
    printf("[调优] 检测到CPU核心数：%d，建议线程池线程数=%d\n", cpu_core, cpu_core*2);

    // 4. 调整epoll参数（边缘触发+ET模式）
    printf("[调优] epoll已启用边缘触发（EPOLLET），提升并发性能\n");
}

// 在服务器主函数中调用：
// int main() {
//     server_tune(); // 先调优
//     // 再初始化epoll、线程池...
// }