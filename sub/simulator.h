#ifndef _SIMULATOR_H_
#define _SIMULATOR_H_

#include "evaluator.h"
#include "priority_queue.h"
#include "non_blocking_queue.h"
#include <pthread.h>
#include <semaphore.h>

// 进程 ID 类型
typedef unsigned int ProcessIdT;

// 进程状态枚举
typedef enum ProcessState {
  unallocated,  // 未分配（空闲的进程槽）
  ready,        // 就绪（等待被调度执行）
  running,      // 运行中（正在 CPU 上执行）
  blocked,      // 阻塞（等待 I/O 事件）
  terminated    // 已终止
} ProcessStateT;

// 进程结构体
typedef struct Process {
  ProcessIdT id;          // 进程 ID
  ProcessStateT state;    // 进程状态
  PriorityT priority;     // 进程当前优先级（可能被提升）
  PriorityT initial_priority;  // 进程初始优先级（用于恢复）
  EvaluatorCodeT code;  // 要执行的代码
  unsigned int PC;      // 程序计数器
  unsigned int cpu_time;  // 本次执行使用的 CPU 时间（抽象单位）
  ReasonT reason;         // 停止执行的原因
  sem_t wait_sem;         // 信号量：用于 simulator_wait 等待进程终止
  pthread_mutex_t wait_mutex;  // 互斥锁：保护进程状态的检查和修改
  int waiters_count;      // 等待该进程终止的线程数量（用于精确唤醒）
} ProcessT;

static PriorityQueueT ready_queue;   // 就绪队列：使用优先级队列实现优先级调度
static NonBlockingPriorityQueueT blocked_queue; // 阻塞队列：使用非阻塞优先级队列存储等待 I/O 的进程（也支持优先级，但不阻塞）
static ProcessT* processes;

static int* thread_ids;             // 线程标识号数组（用于传递给线程函数）
static pthread_t* worker_threads;  // 工作线程数组（pthread_t 是值类型，不是指针）
static int max_processes; 
static int num_worker_threads;
static PriorityT max_priority_level;

static sem_t available_process_slots;
static pthread_mutex_t process_alloc_mutex;

// 空闲进程 ID 队列（用于 O(1) 时间复杂度的分配和释放）
// 直接存储进程 ID（1 到 max_processes），而不是索引
static NonBlockingQueueT free_process_ids;

// 启动模拟器
// 参数: threads - 工作线程的数量
//      max_processes - 最大进程数量
//      max_priority_level - 最大优先级级别
void simulator_start(int threads, int max_processes, PriorityT max_priority_level);

// 停止模拟器并清理所有资源
// 需要停止所有线程，清理所有进程，释放所有资源
void simulator_stop();

// 创建一个新进程（带优先级）
// 参数: code - 要执行的代码（EvaluatorCodeT）
//      priority - 进程的初始优先级
// 返回: 新创建的进程 ID
ProcessIdT simulator_create_process_with_priority(EvaluatorCodeT const code, PriorityT priority);

// 创建一个新进程（默认优先级为 0）
// 参数: code - 要执行的代码（EvaluatorCodeT）
// 返回: 新创建的进程 ID
// 注意: 这是 simulator_create_process_with_priority 的便捷版本，默认优先级为 0
ProcessIdT simulator_create_process(EvaluatorCodeT const code);

// 等待指定进程终止
// 参数: pid - 要等待的进程 ID
// 如果进程已经终止，立即返回；否则阻塞等待
void simulator_wait(ProcessIdT pid);

// 处理 I/O 事件
// 唤醒一个阻塞的进程，将其移回就绪队列
void simulator_event();

// 处理 I/O 终止事件
// 唤醒所有阻塞的进程，使它们终止
void simulator_event_terminate();

// 提升一个低优先级进程的优先级
// 由 booster_daemon 定期调用
void simulator_boost_priority();

// 工作线程函数
// 参数: arg - 指向线程标识号的指针（会被转换为 int）
// 返回: NULL
void* simulator_routine(void* arg);

// 释放进程槽（内部辅助函数）
// 当进程终止时调用，将进程状态设为 unallocated 并释放槽位
// 这样进程 ID 就可以被重新使用了
// 参数: pid - 要释放的进程 ID
void simulator_release_process_slot(ProcessIdT pid);

#endif
