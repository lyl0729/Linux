#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>

// 任务结构体：存放要执行的函数和参数
typedef struct {
    void (*function)(void *);  // 任务函数
    void *argument;            // 任务函数参数
} ThreadPoolTask;

// 线程池结构体（必须和你的代码中定义一致！）
typedef struct {
    pthread_mutex_t lock;          // 线程池互斥锁
    pthread_cond_t notify;         // 线程池条件变量
    pthread_t *threads;            // 工作线程数组
    ThreadPoolTask *queue;         // 任务队列
    int thread_count;              // 线程池中的线程数量
    int queue_size;                // 任务队列的最大容量
    int head;                      // 任务队列头指针（取任务）
    int tail;                      // 任务队列尾指针（加任务）
    int count;                     // 当前任务队列中的任务数量
    int shutdown;                  // 线程池关闭标记：0-运行 1-关闭
} ThreadPool;

// 函数前置声明
int thread_pool_destroy(ThreadPool *pool);
// 工作线程的核心函数（线程池的"工人"，循环取任务执行）
static void *thread_pool_worker(void *arg) {
    ThreadPool *pool = (ThreadPool *)arg;
    ThreadPoolTask task;

    while (1) {
        // 1. 加锁：访问任务队列必须加锁
        pthread_mutex_lock(&(pool->lock));

        // 2. 等待：队列空且未关闭时，等待任务通知
        while (pool->count == 0 && !pool->shutdown) {
            pthread_cond_wait(&(pool->notify), &(pool->lock));
        }

        // 3. 检查是否要退出（线程池关闭且队列空）
        if (pool->shutdown && pool->count == 0) {
            pthread_mutex_unlock(&(pool->lock));
            pthread_exit(NULL);
        }

        // 4. 从队列取任务（环形队列）
        task.function = pool->queue[pool->head].function;
        task.argument = pool->queue[pool->head].argument;
        pool->head = (pool->head + 1) % pool->queue_size;
        pool->count--;

        // 5. 解锁：取完任务就解锁，避免执行任务时占用锁
        pthread_mutex_unlock(&(pool->lock));

        // 6. 执行任务（核心：调用传入的函数）
        if (task.function != NULL) {
            task.function(task.argument);
        }
    }

    pthread_exit(NULL);
    return NULL;
}

// 向线程池添加任务（修复你的原有函数，增强错误处理）
int thread_pool_add(ThreadPool *pool, void (*function)(void *), void *argument)
{
    int err = 0;
    int next;

    // 1. 入参校验（小白提示：避免传空指针导致崩溃）
    if (pool == NULL || function == NULL) {
        fprintf(stderr, "[线程池] 错误：pool或function为空！\n");
        return -1;
    }

    // 2. 加锁（小白提示：操作共享队列必须加锁，否则多线程会乱）
    if (pthread_mutex_lock(&(pool->lock)) != 0) {
        fprintf(stderr, "[线程池] 错误：加锁失败！errno=%d\n", errno);
        return -1;
    }

    // 3. 计算下一个任务位置（环形队列：避免队列溢出）
    next = (pool->tail + 1) % pool->queue_size;

    // 4. 检查队列/线程池状态
    do {
        // 4.1 队列满了，无法加任务
        if (pool->count == pool->queue_size) {
            fprintf(stderr, "[线程池] 错误：任务队列已满！\n");
            err = -1;
            break;
        }

        // 4.2 线程池已关闭，拒绝加任务
        if (pool->shutdown) {
            fprintf(stderr, "[线程池] 错误：线程池已关闭，无法加任务！\n");
            err = -1;
            break;
        }

        // 5. 添加任务到队列尾部
        pool->queue[pool->tail].function = function;
        pool->queue[pool->tail].argument = argument;
        pool->tail = next;
        pool->count++;

        // 6. 通知等待的线程：有新任务了！
        if (pthread_cond_signal(&(pool->notify)) != 0) {
            fprintf(stderr, "[线程池] 错误：发送条件信号失败！errno=%d\n", errno);
            err = -1;
            break;
        }
    } while (0);  // 小白提示：do-while只执行一次，方便break退出

    // 7. 解锁（无论成功失败，必须解锁！否则会导致死锁）
    if (pthread_mutex_unlock(&(pool->lock)) != 0) {
        fprintf(stderr, "[线程池] 错误：解锁失败！errno=%d\n", errno);
        err = -1;
    }

    return err;
}

// 创建线程池（小白必备：初始化线程池，否则add任务会崩溃）
ThreadPool *thread_pool_create(int thread_count, int queue_size) {
    ThreadPool *pool = NULL;
    int i;

    // 1. 参数校验（线程数/队列数必须>0）
    if (thread_count <= 0 || queue_size <= 0) {
        fprintf(stderr, "[线程池] 错误：线程数/队列大小必须大于0！\n");
        return NULL;
    }

    // 2. 分配线程池内存
    pool = (ThreadPool *)malloc(sizeof(ThreadPool));
    if (pool == NULL) {
        fprintf(stderr, "[线程池] 错误：分配内存失败！errno=%d\n", errno);
        return NULL;
    }

    // 3. 初始化线程池参数
    pool->thread_count = thread_count;
    pool->queue_size = queue_size;
    pool->head = 0;
    pool->tail = 0;
    pool->count = 0;
    pool->shutdown = 0;

    // 4. 分配线程数组内存
    pool->threads = (pthread_t *)malloc(thread_count * sizeof(pthread_t));
    if (pool->threads == NULL) {
        fprintf(stderr, "[线程池] 错误：分配线程数组失败！\n");
        free(pool);
        return NULL;
    }

    // 5. 分配任务队列内存
    pool->queue = (ThreadPoolTask *)malloc(queue_size * sizeof(ThreadPoolTask));
    if (pool->queue == NULL) {
        fprintf(stderr, "[线程池] 错误：分配任务队列失败！\n");
        free(pool->threads);
        free(pool);
        return NULL;
    }

    // 6. 初始化互斥锁和条件变量
    if (pthread_mutex_init(&(pool->lock), NULL) != 0 ||
        pthread_cond_init(&(pool->notify), NULL) != 0) {
        fprintf(stderr, "[线程池] 错误：初始化锁/条件变量失败！\n");
        free(pool->queue);
        free(pool->threads);
        free(pool);
        return NULL;
    }

    // 7. 创建工作线程（小白提示：创建thread_count个"工人"线程）
    for (i = 0; i < thread_count; i++) {
        if (pthread_create(&(pool->threads[i]), NULL, thread_pool_worker, pool) != 0) {
            fprintf(stderr, "[线程池] 错误：创建线程%d失败！\n", i);
            // 创建失败时，销毁已创建的资源
            thread_pool_destroy(pool);
            return NULL;
        }
    }

    printf("[线程池] 成功：创建%d个线程，队列大小%d\n", thread_count, queue_size);
    return pool;
}

// 销毁线程池（小白必备：程序退出时释放资源，避免内存泄漏）
int thread_pool_destroy(ThreadPool *pool) {
    if (pool == NULL) {
        fprintf(stderr, "[线程池] 错误：pool为空！\n");
        return -1;
    }

    // 1. 加锁，标记线程池关闭
    if (pthread_mutex_lock(&(pool->lock)) != 0) {
        fprintf(stderr, "[线程池] 错误：销毁时加锁失败！\n");
        return -1;
    }
    pool->shutdown = 1;
    pthread_mutex_unlock(&(pool->lock));

    // 2. 唤醒所有等待的线程（让线程退出）
    pthread_cond_broadcast(&(pool->notify));

    // 3. 等待所有线程退出
    for (int i = 0; i < pool->thread_count; i++) {
        pthread_join(pool->threads[i], NULL);
    }

    // 4. 释放内存+销毁锁
    free(pool->threads);
    free(pool->queue);
    pthread_mutex_destroy(&(pool->lock));
    pthread_cond_destroy(&(pool->notify));
    free(pool);

    printf("[线程池] 成功：销毁完成\n");
    return 0;
}