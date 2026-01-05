#include "priority_queue.h"
#include "utilities.h"

#include <assert.h>
#include <semaphore.h>
#include <stdio.h>
#include "non_blocking_queue.h"

// 创建并初始化优先级队列
// 需要创建指定数量的子队列（阻塞队列）
void priority_queue_create(PriorityQueueT* queue, unsigned int number_of_queues) {
  assert(queue);
  assert(number_of_queues > 0);
  assert(number_of_queues <= MAX_PRIORITY_LEVELS);
  
  // 保存优先级级别的数量
  queue->num_priority_levels = number_of_queues;
  
  // 为每个优先级级别创建一个阻塞队列
  for (unsigned int i = 0; i < number_of_queues; i++) {
    queue->queues[i] = (BlockingQueueT*)checked_malloc(sizeof(BlockingQueueT));
    blocking_queue_create(queue->queues[i]);
  }
  
  // 将未使用的队列指针设为 NULL（可选，但更安全）
  for (unsigned int i = number_of_queues; i < MAX_PRIORITY_LEVELS; i++) {
    queue->queues[i] = NULL;
  }
  
  // 初始化优先级队列自己的信号量（初始值为 0，表示队列为空）
  sem_init(&queue->sem, 0, 0);
  queue->terminated = 0;  // 初始化终止标志
}

// 销毁优先级队列并释放所有资源
// 需要销毁所有子队列
void priority_queue_destroy(PriorityQueueT* queue) {
  assert(queue);
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    blocking_queue_destroy(queue->queues[i]);
    checked_free(queue->queues[i]);
  }
  // 销毁优先级队列自己的信号量
  sem_destroy(&queue->sem);
}

// 向指定优先级的队列中推入一个值
// 需要根据优先级级别选择对应的子队列
// 使用 blocking_queue_push，它会将元素放到队列末尾，实现 Round Robin 调度
// push 到任何队列时，都唤醒优先级队列信号量上的等待线程
void priority_queue_push(PriorityQueueT* queue, PriorityT level, unsigned int value) {
  assert(queue);
  assert(level < queue->num_priority_levels);
  assert(value);
  // 将元素推入对应优先级的阻塞队列（会自动放到末尾，实现 Round Robin）
  blocking_queue_push(queue->queues[level], value);
  
  // 唤醒优先级队列信号量上的等待线程（如果有的话）
  // 这样当所有队列都为空时，在优先级队列信号量上等待的线程也能被唤醒
  debug_sem_post(&queue->sem, "priority_queue->sem (push, level=%u, value=%u)", level, value);
}

// 从优先级队列中弹出一个值
// 从最高优先级的非空队列中弹出元素
// 如果所有队列都为空，会在优先级队列自己的信号量上阻塞等待
// 被唤醒后重新检查所有队列，确保能处理更高优先级的元素
// 返回: 0 如果成功弹出值，1 如果队列被终止
int priority_queue_pop(PriorityQueueT* queue, unsigned int *value) {
  assert(queue);
  assert(value);

  // 使用循环，直到成功弹出或队列终止
  while (1) {
    // 首先尝试从非空队列中弹出（非阻塞）
    // 从最高优先级到最低优先级遍历
    for (int level = 0; level < queue->num_priority_levels; level++) {
      // 快速检查队列是否为空（避免不必要的锁竞争）
      if (!blocking_queue_empty(queue->queues[level])) {
        // 队列不为空，尝试弹出（在队列不为空时，blocking_queue_pop 不会阻塞）
        if (blocking_queue_pop(queue->queues[level], value) == 0) {
          return 0;  // 成功弹出
        }
        // 如果 pop 失败（可能是竞态条件，其他线程已经弹出），继续下一个队列
      }
    }
    
    // 所有队列都为空，需要在优先级队列自己的信号量上阻塞等待
    // 先检查是否已终止
    if (queue->terminated) {
      return 1;  // 返回 1 表示队列已终止
    }
    
    // 等待信号量（如果队列为空，会阻塞在这里）
    debug_sem_wait(&queue->sem, "priority_queue->sem (pop)");
    
    // 被唤醒后，检查是否因为终止而唤醒
    if (queue->terminated) {
      return 1;  // 返回 1 表示队列已终止
    }
    
    // 被唤醒后，循环继续，重新检查所有队列（可能有元素被 push 进来了）
    // 如果仍然为空，会再次等待信号量
  }
}

// 非阻塞地从优先级队列中弹出一个值
// 如果队列为空，立即返回 1，不阻塞
// 参数: queue - 目标优先级队列
//      value - 用于存储弹出值的指针
// 返回: 0 如果成功弹出值，1 如果队列为空
int priority_queue_try_pop(PriorityQueueT* queue, unsigned int* value) {
  assert(queue);
  assert(value);

  // 尝试从非空队列中弹出（非阻塞）
  // 从最高优先级到最低优先级遍历
  for (int level = 0; level < queue->num_priority_levels; level++) {
    // 先检查队列是否为空，避免不必要的锁操作
    if (!blocking_queue_empty(queue->queues[level])) {
      // 队列不为空，尝试弹出（在队列不为空时，blocking_queue_pop 不会阻塞）
      if (blocking_queue_pop(queue->queues[level], value) == 0) {
        return 0;  // 成功弹出
      }
      // 如果 pop 失败（可能是竞态条件，其他线程已经弹出），继续下一个队列
    }
  }
  
  // 所有队列都为空，直接返回失败（不阻塞）
  return 1;
}

// 检查优先级队列是否为空
// 需要检查所有子队列是否都为空
int priority_queue_empty(PriorityQueueT* queue) {
  assert(queue);
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    if (!blocking_queue_empty(queue->queues[i])) {
      return 0;
    }
  }
  return 1;
}

// 获取优先级队列的总长度
// 需要计算所有子队列的元素数量之和
int priority_queue_length(PriorityQueueT* queue) {
  assert(queue);
  int length = 0;
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    length += blocking_queue_length(queue->queues[i]);
  }
  return length;
}

// 终止优先级队列
// 需要终止所有子队列，并唤醒所有等待的线程
void priority_queue_terminate(PriorityQueueT* queue) {
  assert(queue);
  // 设置终止标志
  queue->terminated = 1;
  
  // 终止所有子队列
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    blocking_queue_terminate(queue->queues[i]);
  }
  
  // 唤醒所有在优先级队列信号量上等待的线程
  for (int i = 0; i < MAX_WAITING_THREADS; i++) {
    debug_sem_post(&queue->sem, "priority_queue->sem (terminate, %d/%d)", i+1, MAX_WAITING_THREADS);
  }
}

// ========== 非阻塞优先级队列实现（用于 blocked_queue）==========

// 创建并初始化非阻塞优先级队列
void non_blocking_priority_queue_create(NonBlockingPriorityQueueT* queue, unsigned int number_of_queues) {
  assert(queue);
  assert(number_of_queues > 0);
  assert(number_of_queues <= MAX_PRIORITY_LEVELS);
  
  // 保存优先级级别的数量
  queue->num_priority_levels = number_of_queues;
  
  // 为每个优先级级别创建一个非阻塞队列
  for (unsigned int i = 0; i < number_of_queues; i++) {
    queue->queues[i] = (NonBlockingQueueT*)checked_malloc(sizeof(NonBlockingQueueT));
    non_blocking_queue_create(queue->queues[i]);
  }
  
  // 将未使用的队列指针设为 NULL（可选，但更安全）
  for (unsigned int i = number_of_queues; i < MAX_PRIORITY_LEVELS; i++) {
    queue->queues[i] = NULL;
  }
}

// 销毁非阻塞优先级队列并释放所有资源
void non_blocking_priority_queue_destroy(NonBlockingPriorityQueueT* queue) {
  assert(queue);
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    non_blocking_queue_destroy(queue->queues[i]);
    checked_free(queue->queues[i]);
  }
}

// 向指定优先级的队列中推入一个值
void non_blocking_priority_queue_push(NonBlockingPriorityQueueT* queue, PriorityT level, unsigned int value) {
  assert(queue);
  assert(level < queue->num_priority_levels);
  assert(value);
  // 将元素推入对应优先级的非阻塞队列
  non_blocking_queue_push(queue->queues[level], value);
}

// 从非阻塞优先级队列中弹出一个值（非阻塞）
// 返回: 0 如果成功弹出值，1 如果队列为空
int non_blocking_priority_queue_pop(NonBlockingPriorityQueueT* queue, unsigned int* value) {
  assert(queue);
  assert(value);

  // 尝试从非空队列中弹出（非阻塞）
  // 从最高优先级到最低优先级遍历
  for (int level = 0; level < queue->num_priority_levels; level++) {
    // 先检查队列是否为空，避免不必要的锁操作
    if (!non_blocking_queue_empty(queue->queues[level])) {
      // 队列不为空，尝试弹出（非阻塞）
      if (non_blocking_queue_pop(queue->queues[level], value) == 0) {
        return 0;  // 成功弹出
      }
      // 如果 pop 失败（可能是竞态条件，其他线程已经弹出），继续下一个队列
    }
  }
  
  // 所有队列都为空，直接返回失败（不阻塞）
  return 1;
}

// 检查非阻塞优先级队列是否为空
int non_blocking_priority_queue_empty(NonBlockingPriorityQueueT* queue) {
  assert(queue);
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    if (!non_blocking_queue_empty(queue->queues[i])) {
      return 0;
    }
  }
  return 1;
}

// 获取非阻塞优先级队列的总长度
int non_blocking_priority_queue_length(NonBlockingPriorityQueueT* queue) {
  assert(queue);
  int length = 0;
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    length += non_blocking_queue_length(queue->queues[i]);
  }
  return length;
}
