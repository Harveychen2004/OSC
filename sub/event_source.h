#ifndef _EVENT_SOURCE_H_
#define _EVENT_SOURCE_H_

#include <unistd.h>

// 启动事件源组件
// 事件源定期向模拟器发送 I/O 事件通知
// 参数: interval - 事件间隔时间（微秒）
void event_source_start(useconds_t interval);

// 停止事件源组件并清理资源
// 需要停止事件源线程
void event_source_stop();

#endif
