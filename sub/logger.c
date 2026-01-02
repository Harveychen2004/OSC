#include "logger.h"
#include "utilities.h"

#include <pthread.h>
#include <stdio.h>

#include <assert.h>
#include <time.h>

// 日志系统的互斥锁，用于保护共享资源（消息计数器等）
pthread_mutex_t logger_mutex;
// 消息计数器，用于为每条日志消息分配唯一编号
unsigned long long message_counter = 0;
// 日志流启用标志
static int logger_stream_enabled = 0;
static int debug_stream_enabled = 0;
static int priority_stream_enabled = 0;

// 启动日志系统
// 需要初始化互斥锁和消息计数器，并保存日志流启用标志
void logger_start(int logger_stream, int debug_stream, int priority_stream) {
    pthread_mutex_init(&logger_mutex, NULL);
    message_counter = 0;
    
    // 保存日志流启用标志（非零值表示启用）
    logger_stream_enabled = logger_stream;
    debug_stream_enabled = debug_stream;
    priority_stream_enabled = priority_stream;
}

// 停止日志系统并清理资源
// 需要销毁互斥锁
void logger_stop() {
    pthread_mutex_destroy(&logger_mutex);
    logger_stream_enabled = 0;
    debug_stream_enabled = 0;
    priority_stream_enabled = 0;
}

// 写入普通日志消息（带编号）
// 需要线程安全地递增消息计数器并输出消息
void logger_write(char const* message) {
    assert(message != NULL);
    // 如果日志流未启用，直接返回
    if (!logger_stream_enabled) { return; }
    
    // 在锁外获取时间和格式化（使用线程安全的 localtime_r）
    time_t now = time(NULL);
    struct tm tm_result;
    struct tm *tm_now = localtime_r(&now, &tm_result);  // 线程安全版本，使用本地缓冲区
    
    // 只在锁内进行需要同步的操作：递增计数器、输出
    pthread_mutex_lock(&logger_mutex);
    message_counter++;
    fprintf(stdout, "%llu : %02d:%02d:%02d : [Log] %s\n", message_counter, tm_now->tm_hour, tm_now->tm_min, tm_now->tm_sec, message);
    pthread_mutex_unlock(&logger_mutex);
}

// 写入调试日志消息
// 仅在 debug_stream 启用时输出
void debug_write(char const* message) {
    assert(message != NULL);
    // 如果调试流未启用，直接返回
    if (!debug_stream_enabled) { return; }
    
    // 在锁外获取时间和格式化（使用线程安全的 localtime_r）
    time_t now = time(NULL);
    struct tm tm_result;
    struct tm *tm_now = localtime_r(&now, &tm_result);  // 线程安全版本，使用本地缓冲区
    
    // 只在锁内进行需要同步的操作：递增计数器、输出
    pthread_mutex_lock(&logger_mutex);
    message_counter++;
    fprintf(stdout, "%llu : %02d:%02d:%02d : [Debug] %s\n", message_counter, tm_now->tm_hour, tm_now->tm_min, tm_now->tm_sec, message);
    pthread_mutex_unlock(&logger_mutex);
}

// 写入优先级日志消息
// 仅在 priority_stream 启用时输出
void priority_write(char const* message) {
    assert(message != NULL);
    // 如果优先级流未启用，直接返回
    if (!priority_stream_enabled) { return; }
    
    // 在锁外获取时间和格式化（使用线程安全的 localtime_r）
    time_t now = time(NULL);
    struct tm tm_result;
    struct tm *tm_now = localtime_r(&now, &tm_result);  // 线程安全版本，使用本地缓冲区
    
    // 只在锁内进行需要同步的操作：递增计数器、输出
    pthread_mutex_lock(&logger_mutex);
    message_counter++;
    fprintf(stdout, "%llu : %02d:%02d:%02d : [Priority] %s\n", message_counter, tm_now->tm_hour, tm_now->tm_min, tm_now->tm_sec, message);
    pthread_mutex_unlock(&logger_mutex);
}
