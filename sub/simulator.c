#include "simulator.h"
#include "list.h"
#include "non_blocking_queue.h"
#include "blocking_queue.h"
#include "utilities.h"
#include "logger.h"

// 启动模拟器
// 需要创建指定数量的工作线程，初始化进程管理数据结构
// 工作线程负责从就绪队列中取出进程并执行
void simulator_start(int thread_count, int max_processes, PriorityT max_priority_level) {
}

// 停止模拟器并清理所有资源
// 需要停止所有工作线程，清理所有进程，释放所有资源
void simulator_stop() {
}

// 创建一个新进程
// 需要分配进程 ID，初始化进程状态，将进程加入就绪队列
// 返回: 新创建的进程 ID（0 表示失败）
ProcessIdT simulator_create_process(EvaluatorCodeT const code) {
  ProcessIdT pid = 0;
  return pid;
}

// 等待指定进程终止
// 如果进程已经终止，立即返回；否则阻塞等待直到进程终止
void simulator_wait(ProcessIdT pid) {
}

// 处理 I/O 事件
// 从阻塞队列中取出一个进程，将其移回就绪队列
void simulator_event() {
}

// 处理 I/O 终止事件
// 唤醒所有阻塞的进程，使它们终止
void simulator_event_terminate() {
}

// 提升一个低优先级进程的优先级
// 选择一个低优先级的就绪进程，提升其优先级级别
// 由 booster_daemon 定期调用
void simulator_boost_priority() {
}
