#include "booster_daemon.h"
#include "utilities.h"
#include "simulator.h"

#include <pthread.h>
#include <assert.h>

void* booster_daemon_routine(void* arg) {
    // 从全局变量读取间隔时间
    useconds_t interval = booster_daemon_interval;
    assert(interval > 0);
    while (1) {
        // 检查终止标志（需要锁保护）
        debug_mutex_lock(&booster_daemon_mutex, "booster_daemon_mutex (routine, check)");
        int terminated = booster_daemon_terminated;
        debug_mutex_unlock(&booster_daemon_mutex, "booster_daemon_mutex (routine, check)");
        
        if (terminated) {
            break;
        }
        
        simulator_boost_priority();  // 调用 simulator_boost_priority 提升进程优先级
        usleep(interval);   // 等待指定间隔后再次调用
    }
    return NULL;
}

// 启动优先级提升守护进程
// 创建一个线程，定期（每隔 interval 微秒）调用 simulator_boost_priority()
// 来提升一个低优先级进程的优先级级别
void booster_daemon_start(useconds_t interval) {
    assert(interval > 0);
    
    // 将间隔时间保存到全局变量
    debug_mutex_lock(&booster_daemon_mutex, "booster_daemon_mutex (start, init)");
    booster_daemon_interval = interval;
    booster_daemon_terminated = 0;  // 确保终止标志为 0
    debug_mutex_unlock(&booster_daemon_mutex, "booster_daemon_mutex (start, init)");
    
    // 创建线程
    int ret = pthread_create(&booster_daemon_thread, NULL, booster_daemon_routine, NULL);
    assert(ret == 0);
    
    debug_mutex_lock(&booster_daemon_mutex, "booster_daemon_mutex (start, mark_created)");
    booster_daemon_thread_created = 1;  // 标记线程已创建
    debug_mutex_unlock(&booster_daemon_mutex, "booster_daemon_mutex (start, mark_created)");
}

// 停止优先级提升守护进程并清理资源
// 需要停止守护进程线程，等待它完成
void booster_daemon_stop() {
    debug_mutex_lock(&booster_daemon_mutex, "booster_daemon_mutex (stop, check)");
    // pthread_t 是值类型（不是指针），使用标志变量来检查线程是否已创建
    if (booster_daemon_thread_created) {
        // 设置终止标志，让 booster_daemon_routine 退出循环
        booster_daemon_terminated = 1;
        debug_mutex_unlock(&booster_daemon_mutex, "booster_daemon_mutex (stop, before_join)");  // 释放锁，让 booster_daemon_routine 可以检查标志
        
        // 等待线程完成（在锁外等待，避免死锁）
        pthread_join(booster_daemon_thread, NULL);
        
        // 重新获取锁，重置标志
        debug_mutex_lock(&booster_daemon_mutex, "booster_daemon_mutex (stop, reset)");
        booster_daemon_thread_created = 0;  // 重置标志
        booster_daemon_terminated = 0;  // 重置终止标志
    }
    debug_mutex_unlock(&booster_daemon_mutex, "booster_daemon_mutex (stop, final)");
}
