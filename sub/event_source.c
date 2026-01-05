#include "event_source.h"
#include "utilities.h"
#include "simulator.h"

#include <pthread.h>
#include <time.h>
#include <assert.h>

void* event_source_routine(void* arg) {
    // 从全局变量读取间隔时间（不再从参数读取，避免局部变量被销毁的问题）
    useconds_t interval = event_source_interval;
    assert(interval > 0);
    while (1) {
        // 检查终止标志（需要锁保护）
        debug_mutex_lock(&event_source_mutex, "event_source_mutex (routine, check)");
        int terminated = event_source_terminated;
        debug_mutex_unlock(&event_source_mutex, "event_source_mutex (routine, check)");
        
        if (terminated) {
            break;
        }
        
        simulator_event();  // 调用 simulator_event 处理 I/O 事件
        usleep(interval);   // 等待指定间隔后再次调用
    }
    return NULL;
}

// 启动事件源组件
// 创建一个线程，定期（每隔 interval 微秒）调用 simulator_event()
// 来模拟 I/O 事件，唤醒阻塞的进程
void event_source_start(useconds_t interval) {
    assert(interval > 0);
    
    // 将间隔时间保存到全局变量（避免传递局部变量地址的问题）
    debug_mutex_lock(&event_source_mutex, "event_source_mutex (start, init)");
    event_source_interval = interval;
    event_source_terminated = 0;  // 确保终止标志为 0
    debug_mutex_unlock(&event_source_mutex, "event_source_mutex (start, init)");
    
    // 创建线程（不再传递参数，因为 interval 已经保存在全局变量中）
    int ret = pthread_create(&event_source_thread, NULL, event_source_routine, NULL);
    assert(ret == 0);
    
    debug_mutex_lock(&event_source_mutex, "event_source_mutex (start, mark_created)");
    event_source_thread_created = 1;  // 标记线程已创建
    debug_mutex_unlock(&event_source_mutex, "event_source_mutex (start, mark_created)");
}

// 停止事件源组件并清理资源
// 需要停止事件源线程，等待它完成
void event_source_stop() {
    debug_mutex_lock(&event_source_mutex, "event_source_mutex (stop, check)");
    // pthread_t 是值类型（不是指针），使用标志变量来检查线程是否已创建
    if (event_source_thread_created) {
        // 设置终止标志，让 event_source_routine 退出循环
        event_source_terminated = 1;
        debug_mutex_unlock(&event_source_mutex, "event_source_mutex (stop, before_join)");  // 释放锁，让 event_source_routine 可以检查标志
        
        // 等待线程完成（在锁外等待，避免死锁）
        pthread_join(event_source_thread, NULL);
        
        // 重新获取锁，重置标志
        debug_mutex_lock(&event_source_mutex, "event_source_mutex (stop, reset)");
        event_source_thread_created = 0;  // 重置标志
        event_source_terminated = 0;  // 重置终止标志
    }
    debug_mutex_unlock(&event_source_mutex, "event_source_mutex (stop, final)");
    
    // 注意：pthread_t 是值类型，不需要 checked_free
    // pthread_t 是系统管理的资源，通过 pthread_join 来等待线程结束
    // 只有通过 malloc/checked_malloc 分配的内存才需要 checked_free
}

