#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <pthread.h>

// 任务结构体
typedef struct {
    void (*function)(void *);  // 任务函数
    void *argument;            // 任务参数
} Task;

// 线程池结构体
typedef struct {
    pthread_mutex_t lock;      // 线程池锁
    pthread_cond_t notify;     // 条件变量
    pthread_t *threads;        // 线程数组
    Task *queue;               // 任务队列
    int thread_count;          // 线程数量
    int queue_size;            // 队列大小
    int head;                  // 队列头
    int tail;                  // 队列尾
    int count;                 // 队列中任务数量
    int shutdown;              // 线程池关闭标志
    int started;               // 已启动的线程数量
} ThreadPool;

// 线程池API
ThreadPool *thread_pool_create(int thread_count, int queue_size);
int thread_pool_add(ThreadPool *pool, void (*function)(void *), void *argument);
int thread_pool_destroy(ThreadPool *pool, int graceful);

#endif // THREAD_POOL_H
