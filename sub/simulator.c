#include "simulator.h"
#include "list.h"
#include "non_blocking_queue.h"
#include "blocking_queue.h"
#include "utilities.h"
#include "logger.h"

#include <pthread.h>
#include <semaphore.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

// 工作线程函数
// 每个工作线程运行这个函数，从就绪队列中取出进程并执行
// 参数: arg - 指向线程标识号的指针（会被转换为 int）
// 返回: NULL
void* simulator_routine(void* arg) {
  // 将 void* 转换为线程标识号
  int thread_id = *(int*)arg;
  
  // 格式化日志消息：将 thread_id 嵌入到字符串中
  char message[256];
  snprintf(message, sizeof(message), "Worker thread %d started", thread_id);
  logger_write(message);
  
  // TODO: 实现工作线程的主循环
  // 从就绪队列中取出进程并执行
  
  return NULL;
}

// 启动模拟器
// 需要创建指定数量的工作线程，初始化进程管理数据结构
// 工作线程负责从就绪队列中取出进程并执行
void simulator_start(int thread_count, int max_procs, PriorityT max_pri_level) {
  assert(thread_count > 0);
  assert(max_procs > 0);
  assert(max_pri_level > 0);
  
  // 保存参数到全局变量
  num_worker_threads = thread_count;
  max_processes = max_procs;
  max_priority_level = max_pri_level;
  
  // 分配工作线程数组
  // worker_threads 存储的是 pthread_t 值（线程句柄）（不是指针），所以只需要分配数组
  worker_threads = (pthread_t*)checked_malloc(sizeof(pthread_t) * thread_count);
  
  // 为每个线程分配唯一标识号数组
  // thread_ids 存储的是 int 值，用于传递给线程函数
  thread_ids = (int*)checked_malloc(sizeof(int) * thread_count);
  
  // 创建所有工作线程
  for (int i = 0; i < thread_count; i++) {
    thread_ids[i] = i;  // 线程标识号：0, 1, 2, ...
    // 将 &thread_ids[i] 作为参数传递给线程函数
    int ret = pthread_create(&worker_threads[i], NULL, simulator_routine, &thread_ids[i]);
    assert(ret == 0);  // 确保线程创建成功
  }
  
  // 注意：thread_ids 和 worker_threads 数组不应该在这里释放
  // 因为线程可能还在使用它们，应该在 simulator_stop 中释放

  // 初始化进程数组
  processes = (ProcessT*)checked_malloc(sizeof(ProcessT) * max_processes);
  for (int i = 0; i < max_processes; i++) {
    processes[i].id = (ProcessIdT)(i + 1);
    processes[i].state = unallocated;
    processes[i].code = evaluator_infinite_loop;
    processes[i].PC = 0;
    processes[i].cpu_time = 0;
    processes[i].reason = reason_terminated;
  }

  // 初始化空闲进程 ID 队列（用于 O(1) 时间复杂度的分配）
  // 将所有进程 ID（1 到 max_processes）推入队列
  non_blocking_queue_create(&free_process_ids);
  for (int i = 0; i < max_processes; i++) {
    // 进程 ID 从 1 开始，等于索引 + 1
    ProcessIdT pid = (ProcessIdT)(i + 1);
    non_blocking_queue_push(&free_process_ids, pid);
  }

  // 初始化进程 ID 分配同步机制
  // 信号量初始值为 max_processes，表示有 max_processes 个可用槽位
  sem_init(&available_process_slots, 0, max_processes);
  // 初始化互斥锁，保护进程分配操作
  pthread_mutex_init(&process_alloc_mutex, NULL);
}

// 停止模拟器并清理所有资源
// 需要停止所有工作线程，清理所有进程，释放所有资源
void simulator_stop() {
  // 等待所有工作线程完成
  for (int i = 0; i < num_worker_threads; i++) {
    pthread_join(worker_threads[i], NULL);
  }
  
  // 释放线程标识号数组
  // 注意：必须在所有线程都结束后才能释放，因为线程函数可能还在使用它
  if (thread_ids != NULL) {
    checked_free(thread_ids);
    thread_ids = NULL;
  }
  
  // 释放工作线程数组
  // 注意：worker_threads[i] 是 pthread_t 值类型，不是指针，不能单独释放
  // 只能释放整个数组 worker_threads
  if (worker_threads != NULL) {
    checked_free(worker_threads);
    worker_threads = NULL;
  }

  // 释放进程数组
  if (processes != NULL) {
    checked_free(processes);
    processes = NULL;
  }

  // 销毁空闲进程 ID 队列
  non_blocking_queue_destroy(&free_process_ids);

  // 销毁进程 ID 分配同步机制
  sem_destroy(&available_process_slots);
  pthread_mutex_destroy(&process_alloc_mutex);
}

// 创建一个新进程
// 需要分配进程 ID，初始化进程状态，将进程加入就绪队列
// 时间复杂度: O(1) - 使用空闲进程 ID 队列实现
// 返回: 新创建的进程 ID（0 表示失败）
ProcessIdT simulator_create_process(EvaluatorCodeT const code) {
  // 等待可用的进程槽（如果没有可用槽位，会阻塞等待直到有槽位可用）
  sem_wait(&available_process_slots);

  // 获取互斥锁，保护进程分配操作
  pthread_mutex_lock(&process_alloc_mutex);

  // 从空闲进程 ID 队列中弹出一个进程 ID（O(1) 操作）
  unsigned int pid_value;
  int pop_result = non_blocking_queue_pop(&free_process_ids, &pid_value);
  
  // 断言：应该总是能成功弹出（因为我们已经通过 sem_wait 确保了有可用槽位）
  assert(pop_result == 0);
  ProcessIdT pid = (ProcessIdT)pid_value;
  assert(pid > 0 && pid <= (ProcessIdT)max_processes);

  // 将进程 ID 转换为数组索引（进程 ID 从 1 开始，索引从 0 开始）
  int index = (int)(pid - 1);
  
  // 初始化进程结构体
  processes[index].state = ready;
  processes[index].code = code;
  processes[index].PC = 0;
  processes[index].cpu_time = 0;
  processes[index].reason = reason_timeslice_ended;

  // 释放互斥锁
  pthread_mutex_unlock(&process_alloc_mutex);

  return pid;
}

// 释放进程槽（内部辅助函数）
// 当进程终止时调用，将进程状态设为 unallocated 并释放槽位
// 这样进程 ID 就可以被重新使用了
// 时间复杂度: O(1) - 直接将进程 ID 推回空闲队列
// 参数: pid - 要释放的进程 ID
void simulator_release_process_slot(ProcessIdT pid) {
  assert(pid > 0 && pid <= (ProcessIdT)max_processes);
  int index = (int)(pid - 1);  // 将进程 ID 转换为数组索引

  // 获取互斥锁，保护进程释放操作
  pthread_mutex_lock(&process_alloc_mutex);
  assert(processes[index].id == pid);
  assert(processes[index].state == terminated);

  // 将进程状态设为 unallocated
  processes[index].state = unallocated;
  
  // 释放互斥锁
  pthread_mutex_unlock(&process_alloc_mutex);
    
  // 将进程 ID 推回空闲队列（O(1) 操作）
  non_blocking_queue_push(&free_process_ids, pid);
  
  // 释放进程槽位（增加信号量计数）
  // 这会唤醒一个等待在 simulator_create_process 中的线程
  sem_post(&available_process_slots);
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
