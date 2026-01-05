#include "event_source.h"
#include "utilities.h"
#include "simulator.h"

#include <pthread.h>
#include <time.h>
#include <assert.h>

void* event_source_routine(void* arg) {
    useconds_t interval = *(useconds_t*)arg;
    assert(interval > 0);
    while (1) {
        // 检查终止标志（需要锁保护）
        pthread_mutex_lock(&event_source_mutex);
        int terminated = event_source_terminated;
        pthread_mutex_unlock(&event_source_mutex);
        
        if (terminated) {
            break;
        }
        
        simulator_event();
        usleep(interval);
    }
    return NULL;
}

// 启动事件源组件
// 创建一个线程，定期（每隔 interval 微秒）调用 simulator_event()
// 来模拟 I/O 事件，唤醒阻塞的进程
void event_source_start(useconds_t interval) {
    int ret = pthread_create(&event_source_thread, NULL, event_source_routine, &interval);
    assert(ret == 0);
    pthread_mutex_lock(&event_source_mutex);
    event_source_thread_created = 1;  // 标记线程已创建
    event_source_terminated = 0;  // 确保终止标志为 0
    pthread_mutex_unlock(&event_source_mutex);
}

// 停止事件源组件并清理资源
// 需要停止事件源线程，等待它完成
void event_source_stop() {
    pthread_mutex_lock(&event_source_mutex);
    // pthread_t 是值类型（不是指针），使用标志变量来检查线程是否已创建
    if (event_source_thread_created) {
        // 设置终止标志，让 event_source_routine 退出循环
        event_source_terminated = 1;
        pthread_mutex_unlock(&event_source_mutex);  // 释放锁，让 event_source_routine 可以检查标志
        
        // 等待线程完成（在锁外等待，避免死锁）
        pthread_join(event_source_thread, NULL);
        
        // 重新获取锁，重置标志
        pthread_mutex_lock(&event_source_mutex);
        event_source_thread_created = 0;  // 重置标志
        event_source_terminated = 0;  // 重置终止标志
    }
    pthread_mutex_unlock(&event_source_mutex);
    
    // 注意：pthread_t 是值类型，不需要 checked_free
    // pthread_t 是系统管理的资源，通过 pthread_join 来等待线程结束
    // 只有通过 malloc/checked_malloc 分配的内存才需要 checked_free
}

