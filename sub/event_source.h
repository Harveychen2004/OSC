#ifndef _EVENT_SOURCE_H_
#define _EVENT_SOURCE_H_

#include <unistd.h>
#include <pthread.h>

static pthread_t event_source_thread;
static int event_source_thread_created = 0;
static int event_source_terminated = 0;
static pthread_mutex_t event_source_mutex = PTHREAD_MUTEX_INITIALIZER;
static useconds_t event_source_interval = 0;  // 存储事件源间隔时间

void* event_source_routine(void* arg);

// 启动事件源组件
// 事件源定期向模拟器发送 I/O 事件通知
// 参数: interval - 事件间隔时间（微秒）
void event_source_start(useconds_t interval);

// 停止事件源组件并清理资源
// 需要停止事件源线程
void event_source_stop();

#endif
