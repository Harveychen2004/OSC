#ifndef _BOOSTER_DAEMON_H_
#define _BOOSTER_DAEMON_H_

#include <unistd.h>

// 启动优先级提升守护进程
// 守护进程定期提升低优先级进程的优先级，防止饥饿
// 参数: interval - 提升间隔时间（微秒）
void booster_daemon_start(useconds_t interval);

// 停止优先级提升守护进程并清理资源
// 需要停止守护进程线程
void booster_daemon_stop();

#endif
