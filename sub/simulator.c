#include "simulator.h"
#include "list.h"
#include "non_blocking_queue.h"
#include "blocking_queue.h"
#include "utilities.h"
#include "logger.h"

#include <pthread.h>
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
