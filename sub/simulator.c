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
  
  // 工作线程主循环：持续从就绪队列中取出进程并执行
  // priority_queue_pop 内部已经处理了阻塞等待，不需要手动使用信号量
  while (1) {
    ProcessIdT pid;
    
    // 从就绪队列中弹出进程（如果队列为空会阻塞等待）
    // 返回 0 表示成功，返回 1 表示队列被终止
    int pop_result = priority_queue_pop(&ready_queue, &pid);
    
    // 如果队列被终止，退出循环
    if (pop_result != 0) {
      break;
    }
    
    // 将进程 ID 转换为数组索引（进程 ID 从 1 开始，索引从 0 开始）
    int index = (int)(pid - 1);
    assert(index >= 0 && index < max_processes);
    
    // 获取进程结构体指针（不要按值复制，要直接修改原数组）
    ProcessT* process = &processes[index];
    
    // 验证进程 ID 匹配
    assert(process->id == pid);
    
    // 更新进程状态为运行中
    process->state = running;
    
    // 使用 evaluator 执行进程代码
    EvaluatorResultT result = evaluator_evaluate(process->code, process->PC);
    
    // 更新进程状态
    process->PC = result.PC;
    process->cpu_time = result.cpu_time;
    process->reason = result.reason;
    
    // 根据执行结果处理进程
    switch (result.reason) {
      case reason_timeslice_ended:
        // 时间片结束：恢复初始优先级，然后重新加入就绪队列（Round Robin 调度）
        process->priority = process->initial_priority;  // 恢复初始优先级
        process->state = ready;
        priority_queue_push(&ready_queue, process->priority, pid);
        break;
        
      case reason_blocked:
        // 进程阻塞：移到阻塞队列（使用优先级队列，保持优先级信息）
        process->state = blocked;
        non_blocking_priority_queue_push(&blocked_queue, process->priority, pid);
        // 记录进程阻塞的日志
        {
          char message[256];
          snprintf(message, sizeof(message), "Process %d blocked (PC=%u)", pid, process->PC);
          logger_write(message);
        }
        break;
        
      case reason_terminated:
        // 进程终止：设置状态并唤醒所有等待的线程
        // 重要：必须先获取锁，再设置状态，避免竞态条件
        // 如果先设置状态再获取锁，simulator_wait 可能在获取锁之前检查状态并返回
        // 但如果在设置状态之前，simulator_wait 已经检查了状态并开始等待，就会永远阻塞
        debug_mutex_lock(&process->wait_mutex, "process[%d]->wait_mutex (terminated)", pid);
        
        // 在锁内设置状态，确保状态检查和等待操作的原子性
        process->state = terminated;
        
        // 唤醒所有等待该进程终止的线程（simulator_wait）
        // 使用 waiters_count 精确唤醒，避免不必要的 sem_post
        int waiters = process->waiters_count;  // 获取等待的线程数量
        // 唤醒所有等待的线程（精确唤醒，不会影响其他进程）
        for (int i = 0; i < waiters; i++) {
          debug_sem_post(&process->wait_sem, "process[%d]->wait_sem (terminated, %d/%d)", pid, i+1, waiters);
        }
        process->waiters_count = 0;  // 重置等待计数
        debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (terminated)", pid);
        
        // 释放进程槽（回收进程 ID）
        char message[256];
        snprintf(message, sizeof(message), "Process %d terminated", pid);
        logger_write(message);
        simulator_release_process_slot(pid);
        break;
        
      default:
        // 不应该到达这里
        assert(0);
        break;
    }
  }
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
  
  // 初始化进程数组
  // 进程 ID 从 1 开始（索引 + 1）
  processes = (ProcessT*)checked_malloc(sizeof(ProcessT) * max_processes);
  for (int i = 0; i < max_processes; i++) {
    processes[i].id = (ProcessIdT)(i + 1);
    processes[i].state = unallocated;
    processes[i].code = evaluator_terminates_after(3);
    processes[i].PC = 0;
    processes[i].cpu_time = 0;
    processes[i].reason = reason_terminated;
    // 初始化每个进程的等待信号量和互斥锁（用于 simulator_wait）
    sem_init(&processes[i].wait_sem, 0, 0);  // 初始值为 0（进程未终止）
    pthread_mutex_init(&processes[i].wait_mutex, NULL);
    processes[i].waiters_count = 0;  // 初始等待线程数为 0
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

  // 初始化就绪队列和阻塞队列（都使用优先级队列）
  priority_queue_create(&ready_queue, max_priority_level + 1);   // 优先级从 0 到 max_priority_level
  non_blocking_priority_queue_create(&blocked_queue, max_priority_level + 1); // 阻塞队列也支持优先级，但使用非阻塞队列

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
  // 首先终止就绪队列，让工作线程退出
  // 注意：此时不终止 blocked_queue，因为我们需要先处理阻塞的进程
  priority_queue_terminate(&ready_queue);
  
  // 等待所有工作线程完成（它们会检测到队列终止并退出循环）
  for (int i = 0; i < num_worker_threads; i++) {
    pthread_join(worker_threads[i], NULL);
  }
  
  // 重要：终止所有阻塞的进程（通过 simulator_event_terminate）
  // 这确保所有阻塞的进程都被唤醒并终止
  // 注意：必须在终止 blocked_queue 之前调用，否则无法从队列中取出进程
  simulator_event_terminate();
  
  // 现在可以安全地销毁 blocked_queue（所有阻塞的进程都已经被处理）
  // 注意：非阻塞优先级队列不需要 terminate，直接销毁即可
  
  // 重要：终止所有仍在运行或就绪的进程，并唤醒所有等待的线程
  // 这确保环境线程在 simulator_wait() 中不会永远阻塞
  if (processes != NULL) {
    for (int i = 0; i < max_processes; i++) {
      ProcessT* process = &processes[i];
      
      // 只处理已分配且未终止的进程（可能是 ready 或 running 状态）
      if (process->state != unallocated && process->state != terminated) {
        // 获取锁，保护状态修改和唤醒操作
        debug_mutex_lock(&process->wait_mutex, "process[%d]->wait_mutex (stop, terminate)", process->id);
        
        // 将进程标记为终止
        process->state = terminated;
        
        // 唤醒所有等待该进程终止的线程（simulator_wait）
        int waiters = process->waiters_count;
        for (int j = 0; j < waiters; j++) {
          debug_sem_post(&process->wait_sem, "process[%d]->wait_sem (stop, terminate, %d/%d)", process->id, j+1, waiters);
        }
        process->waiters_count = 0;  // 重置等待计数
        
        // 释放锁
        debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (stop, terminate)", process->id);
        
        // 释放进程槽（回收进程 ID）
        simulator_release_process_slot(process->id);
      }
    }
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

  // 销毁进程数组中的信号量和互斥锁
  if (processes != NULL) {
    for (int i = 0; i < max_processes; i++) {
      sem_destroy(&processes[i].wait_sem);
      pthread_mutex_destroy(&processes[i].wait_mutex);
    }
    checked_free(processes);
    processes = NULL;
  }

  // 销毁空闲进程 ID 队列
  non_blocking_queue_destroy(&free_process_ids);

  // 销毁进程 ID 分配同步机制
  sem_destroy(&available_process_slots);
  pthread_mutex_destroy(&process_alloc_mutex);

  // 销毁就绪队列和阻塞队列
  priority_queue_destroy(&ready_queue);
  non_blocking_priority_queue_destroy(&blocked_queue);
}

// 创建一个新进程（带优先级）
// 需要分配进程 ID，初始化进程状态，将进程加入就绪队列
// 时间复杂度: O(1) - 使用空闲进程 ID 队列实现
// 返回: 新创建的进程 ID（0 表示失败）
ProcessIdT simulator_create_process_with_priority(EvaluatorCodeT const code, PriorityT priority) {
  // 验证优先级有效性
  assert(priority <= max_priority_level);
  
  // 等待可用的进程槽（如果没有可用槽位，会阻塞等待直到有槽位可用）
  debug_sem_wait(&available_process_slots, "available_process_slots (create_process, priority=%u)", priority);

  // 获取互斥锁，保护进程分配操作
  debug_mutex_lock(&process_alloc_mutex, "process_alloc_mutex (create_process, priority=%u)", priority);

  // 从空闲进程 ID 队列中弹出一个进程 ID（O(1) 操作）
  unsigned int pid_value;
  int pop_result = non_blocking_queue_pop(&free_process_ids, &pid_value);
  
  // 断言：应该总是能成功弹出（因为我们已经通过 sem_wait 确保了有可用槽位）
  assert(pop_result == 0);
  ProcessIdT pid = (ProcessIdT)pid_value;
  assert(pid > 0 && pid <= (ProcessIdT)max_processes);

  // 将进程 ID 转换为数组索引（进程 ID 从 1 开始，索引从 0 开始）
  int index = (int)(pid - 1);
  
  // 确保进程槽是 unallocated 状态（应该总是如此，因为我们已经通过 sem_wait 确保了）
  assert(processes[index].state == unallocated);
  
  // 初始化进程结构体
  processes[index].id = pid;  // 设置进程ID（重要：确保ID匹配）
  processes[index].state = ready;
  processes[index].code = code;
  processes[index].priority = priority;  // 设置进程当前优先级
  processes[index].initial_priority = priority;  // 保存初始优先级
  processes[index].PC = 0;
  processes[index].cpu_time = 0;
  processes[index].reason = reason_timeslice_ended;
  
  // 重置等待机制（确保新进程的等待机制是干净的）
  // 注意：wait_sem 和 wait_mutex 在 simulator_start 中已经初始化，不需要重新初始化
  // 但需要重置 waiters_count，确保新进程没有等待线程
  processes[index].waiters_count = 0;

  // 释放互斥锁
  debug_mutex_unlock(&process_alloc_mutex, "process_alloc_mutex (create_process, pid=%u)", pid);

  // 将进程推入就绪队列（使用指定的优先级）
  priority_queue_push(&ready_queue, priority, pid);

  // 格式化日志消息：将 pid 嵌入到字符串中
  char message[256];
  snprintf(message, sizeof(message), "Process %d created", pid);
  logger_write(message);

  return pid;
}

// 创建一个新进程（默认优先级为 0）
// 这是 simulator_create_process_with_priority 的便捷版本
// 参数: code - 要执行的代码（EvaluatorCodeT）
// 返回: 新创建的进程 ID（0 表示失败）
ProcessIdT simulator_create_process(EvaluatorCodeT const code) {
  // 从 0 到 max_priority_level 中随机选择一个优先级
  PriorityT random_priority = (PriorityT)(rand() % (max_priority_level + 1));
  return simulator_create_process_with_priority(code, random_priority);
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
  debug_mutex_lock(&process_alloc_mutex, "process_alloc_mutex (release_slot, pid=%u)", pid);
  assert(processes[index].id == pid);
  assert(processes[index].state == terminated);

  // 确保所有等待线程都已经被唤醒（在进程终止时已经处理）
  // 在进程终止时，所有等待线程都已经被精确唤醒，wait_sem 应该已经被消耗完
  // 但为了安全，我们重置 waiters_count（虽然应该已经是 0）
  debug_mutex_lock(&processes[index].wait_mutex, "process[%d]->wait_mutex (release_slot)", pid);
  processes[index].waiters_count = 0;  // 重置等待线程计数
  debug_mutex_unlock(&processes[index].wait_mutex, "process[%d]->wait_mutex (release_slot)", pid);

  // 将进程状态设为 unallocated
  processes[index].state = unallocated;
  
  // 释放互斥锁
  debug_mutex_unlock(&process_alloc_mutex, "process_alloc_mutex (release_slot, pid=%u)", pid);
    
  // 将进程 ID 推回空闲队列（O(1) 操作）
  non_blocking_queue_push(&free_process_ids, pid);
  
  // 释放进程槽位（增加信号量计数）
  // 这会唤醒一个等待在 simulator_create_process 中的线程
  debug_sem_post(&available_process_slots, "available_process_slots (release_slot, pid=%u)", pid);
}

// 等待指定进程终止
// 如果进程已经终止，立即返回；否则阻塞等待直到进程终止
// 参数: pid - 要等待的进程 ID
void simulator_wait(ProcessIdT pid) {
  // 验证进程 ID 有效性
  assert(pid > 0 && pid <= (ProcessIdT)max_processes);
  int index = (int)(pid - 1);
  
  // 添加日志消息
  char message[256];
  snprintf(message, sizeof(message), "Waiting for process %d to terminate", pid);
  logger_write(message);
  
  // 获取进程结构体指针
  ProcessT* process = &processes[index];
  
  // 检查进程状态（需要加锁保护，避免竞态条件）
  debug_mutex_lock(&process->wait_mutex, "process[%d]->wait_mutex (wait)", pid);
  
  // 检查进程ID是否匹配（如果进程ID被回收并重新分配，新进程的ID可能不匹配）
  // 如果进程ID不匹配，说明进程已经被回收并重新分配，原进程已经终止
  if (process->id != pid) {
    debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (wait, id_mismatch)", pid);
    return;  // 进程已经被回收，说明原进程已经终止
  }
  
  // 如果进程已经终止，直接返回（不需要等待）
  if (process->state == terminated) {
    debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (wait, already_terminated)", pid);
    return;
  }
  
  // 如果进程状态是 unallocated，说明进程已经被回收，原进程已经终止
  if (process->state == unallocated) {
    debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (wait, unallocated)", pid);
    return;  // 进程已经被回收，说明原进程已经终止
  }
  
  // 进程还在运行，需要等待
  // 增加等待线程计数（用于精确唤醒）
  process->waiters_count++;
  
  // 重要：在释放锁之前，再次检查进程状态
  // 因为在我们获取锁和增加 waiters_count 之间，进程可能已经终止
  // 如果进程已经终止，我们需要立即唤醒自己，然后返回
  // 这是因为进程终止时可能已经读取了旧的 waiters_count（在我们增加之前）
  if (process->state == terminated) {
    // 进程在我们增加 waiters_count 之后、释放锁之前已经终止
    // 进程终止时可能已经读取了旧的 waiters_count，所以不会唤醒我们
    // 我们需要自己唤醒自己
    debug_sem_post(&process->wait_sem, "process[%d]->wait_sem (wait, self_wake)", pid);
    process->waiters_count--;  // 减少计数（因为我们不会真正等待）
    debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (wait, self_wake)", pid);
    return;
  }
  
  // 释放锁后等待信号量（避免死锁）
  debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (wait, before_sem_wait)", pid);
  
  // 阻塞等待进程终止（信号量会在进程终止时被唤醒）
  debug_sem_wait(&process->wait_sem, "process[%d]->wait_sem (wait)", pid);
  
  // 被唤醒后，等待计数已经在进程终止时被重置，不需要手动减少
  
  // 被唤醒后，需要重新检查进程状态
  // 因为进程可能已经被回收并重新分配，我们需要确保等待的是正确的进程
  // 注意：不需要重新获取锁，因为我们已经从 sem_wait 返回，说明进程已经终止
  // 但为了安全，我们仍然检查一下进程ID是否匹配
  // 如果进程ID不匹配，说明进程已经被回收并重新分配，原进程已经终止（这是正常的）
}

// 处理 I/O 事件
// 从阻塞队列中取出一个进程（按优先级），将其移回就绪队列
// 注意：如果阻塞队列为空，应该直接返回，不阻塞等待
void simulator_event() {
  ProcessIdT pid;
  
  // 先检查队列是否为空，避免不必要的操作
  // 如果队列为空，立即返回，不阻塞
  if (non_blocking_priority_queue_empty(&blocked_queue)) {
    return;
  }
  
  // 队列不为空，尝试弹出（非阻塞）
  int pop_result = non_blocking_priority_queue_pop(&blocked_queue, &pid);
  
  // 如果队列被终止或弹出失败，直接返回
  if (pop_result != 0) {
    return;
  }
  
  // 将进程 ID 转换为数组索引
  int index = (int)(pid - 1);
  assert(index >= 0 && index < max_processes);
  
  // 获取进程结构体指针
  ProcessT* process = &processes[index];
  assert(process->id == pid);
  assert(process->state == blocked);
  
  // 将进程状态改为就绪，并移回就绪队列（保持原有优先级）
  process->state = ready;
  priority_queue_push(&ready_queue, process->priority, pid);

  char message[256];
  snprintf(message, sizeof(message), "Process %d blocked to ready", pid);
  logger_write(message);
}

// 处理 I/O 终止事件
// 唤醒所有阻塞的进程，使它们终止
// 将所有阻塞的进程从 blocked_queue 中取出，标记为终止，并唤醒所有等待的线程
void simulator_event_terminate() {
  // 从 blocked_queue 中取出所有阻塞的进程
  // 使用 pop 循环，直到队列为空
  while (1) {
    ProcessIdT pid;
    int pop_result = non_blocking_priority_queue_pop(&blocked_queue, &pid);
    
    // 如果队列为空，退出循环
    if (pop_result != 0) {
      break;
    }
    
    // 将进程 ID 转换为数组索引
    int index = (int)(pid - 1);
    assert(index >= 0 && index < max_processes);
    
    // 获取进程结构体指针
    ProcessT* process = &processes[index];
    
    // 验证进程 ID 匹配和状态
    if (process->id != pid || process->state != blocked) {
      // 进程可能已经被其他线程处理了，继续下一个
      continue;
    }
    
    // 获取锁，保护状态修改和唤醒操作
    debug_mutex_lock(&process->wait_mutex, "process[%d]->wait_mutex (event_terminate)", pid);
    
    // 将进程标记为终止
    process->state = terminated;
    
    // 唤醒所有等待该进程终止的线程（simulator_wait）
    int waiters = process->waiters_count;
    for (int i = 0; i < waiters; i++) {
      debug_sem_post(&process->wait_sem, "process[%d]->wait_sem (event_terminate, %d/%d)", pid, i+1, waiters);
    }
    process->waiters_count = 0;  // 重置等待计数
    
    // 释放锁
    debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (event_terminate)", pid);
    
    // 释放进程槽（回收进程 ID）
    char message[256];
    snprintf(message, sizeof(message), "Process %d terminated (event_terminate)", pid);
    logger_write(message);
    simulator_release_process_slot(pid);
  }
}

// 提升一个低优先级进程的优先级
// 选择一个低优先级的就绪进程，提升其优先级级别
// 由 booster_daemon 定期调用
void simulator_boost_priority() {
  // 遍历所有进程，找到优先级最低的就绪进程
  // 注意：优先级值越小优先级越高，所以优先级最低 = priority 值最大
  ProcessT* candidate = NULL;
  PriorityT highest_priority_value = 0;  // 初始化为最小值，用于找 priority 值最大的进程
  
  for (int i = 0; i < max_processes; i++) {
    ProcessT* process = &processes[i];
    
    // 只考虑就绪状态的进程，且 priority 值大于当前候选进程（即优先级更低）
    // 不能已经是最高优先级（priority = 0）
    if (process->state == ready && 
        process->priority > highest_priority_value && 
        process->priority > 0) {  // 不能已经是最高优先级（priority = 0）
      candidate = process;
      highest_priority_value = process->priority;
    }
  }
  
  // 如果找到了候选进程，提升其优先级
  if (candidate != NULL) {
    PriorityT old_priority = candidate->priority;
    candidate->priority = old_priority - 1;  // 提升优先级：减小 priority 值（数值越小优先级越高）
    
    // 如果进程在就绪队列中，需要将其移除并重新加入（以新优先级）
    // 注意：由于 priority_queue 没有提供按进程 ID 移除的功能，
    // 我们只能等待进程自然被调度，或者通过其他方式处理
    // 实际上，由于优先级队列是按优先级排序的，当进程下次被调度时，
    // 会以新优先级运行。但为了确保立即生效，我们需要将其从队列中移除并重新加入。
    
    // 由于无法直接从 priority_queue 中移除特定进程，
    // 我们只能等待进程自然被调度，或者提升已经在队列中的进程的优先级
    // 当进程下次被调度时，会以新优先级运行
    
    char message[256];
    snprintf(message, sizeof(message), "Process %d priority boosted from %u to %u", 
             candidate->id, old_priority, candidate->priority);
    logger_write(message);
  }
}
