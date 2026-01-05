#include "blocking_queue.h"
#include "utilities.h"

#include <assert.h>

// 终止队列：唤醒所有等待的线程
// 通过多次调用 sem_post 来唤醒所有等待的线程（最多唤醒 MAX_WAITING_THREADS 个）
void blocking_queue_terminate(BlockingQueueT* queue) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (terminate)");
  queue->terminated = 1;
  debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (terminate)");
  
  // 多次调用 sem_post 来唤醒所有等待的线程
  for (int i = 0; i < MAX_WAITING_THREADS; i++) {
    debug_sem_post(&queue->sem, "blocking_queue->sem (terminate, %d/%d)", i+1, MAX_WAITING_THREADS);
  }
}

// 创建并初始化阻塞队列
// 需要初始化互斥锁、信号量等同步原语
void blocking_queue_create(BlockingQueueT* queue) {
  assert(queue);
  queue->list_ptr = list_create();
  pthread_mutex_init(&queue->mutex, NULL);
  sem_init(&queue->sem, 0, 0);  // 初始值为 0（队列为空）
  queue->terminated = 0;  // 初始化终止标志
}

// 销毁阻塞队列并释放所有资源
// 需要销毁互斥锁、信号量等同步原语
void blocking_queue_destroy(BlockingQueueT* queue) {
  assert(queue);
  list_destroy(queue->list_ptr);
  pthread_mutex_destroy(&queue->mutex);
  sem_destroy(&queue->sem);
}

// 向队列中推入一个值（非阻塞）
// 需要线程安全地添加元素，并唤醒等待的线程
void blocking_queue_push(BlockingQueueT* queue, unsigned int value) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (push, value=%u)", value);
  list_append(queue->list_ptr, value);
  debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (push, value=%u)", value);
  
  // 增加信号量，唤醒一个等待的线程
  debug_sem_post(&queue->sem, "blocking_queue->sem (push, value=%u)", value);
}

// 从队列中弹出一个值（阻塞）
// 如果队列为空，会阻塞等待直到有元素可弹出或队列被终止
// 返回: 0 如果成功弹出值，1 如果队列被终止
int blocking_queue_pop(BlockingQueueT* queue, unsigned int* value) {
  assert(queue);
  assert(value);
  
  // 先检查是否已终止
  debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (pop, check)");
  if (queue->terminated) {
    debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, terminated)");
    return 1;  // 返回 1 表示队列已终止
  }
  
  // 如果队列不为空，直接弹出
  // 注意：我们不需要等待信号量，因为元素已经存在
  if (!list_empty(queue->list_ptr)) {
    *value = list_pop_front(queue->list_ptr);
    debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, immediate, value=%u)", *value);
    return 0;  // 返回 0 表示成功
  }
  
  // 队列为空，需要等待
  debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, before wait)");
  
  // 使用循环，直到成功弹出或队列终止
  // 因为多个线程可能同时被唤醒，但只有一个能弹出元素
  while (1) {
    // 等待信号量（如果队列为空，会阻塞在这里）
    debug_sem_wait(&queue->sem, "blocking_queue->sem (pop)");
    
    // 被唤醒后，检查是否因为终止而唤醒
    debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (pop, after wait)");
    if (queue->terminated) {
      debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, terminated after wait)");
      return 1;  // 返回 1 表示队列已终止
    }
    
    // 检查队列是否为空（可能被其他线程弹空了）
    if (!list_empty(queue->list_ptr)) {
      // 队列不为空，正常弹出元素
      *value = list_pop_front(queue->list_ptr);
      debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, after wait, value=%u)", *value);
      return 0;  // 返回 0 表示成功
    }
    
    // 队列为空（被其他线程弹空了），释放锁，继续等待
    debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, empty after wait)");
    // 循环继续，再次等待信号量
  }
}


// 检查队列是否为空
int blocking_queue_empty(BlockingQueueT* queue) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (empty)");
  int empty = list_empty(queue->list_ptr);
  debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (empty, result=%d)", empty);
  return empty;
}

// 获取队列长度
int blocking_queue_length(BlockingQueueT* queue) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (length)");
  int length = list_length(queue->list_ptr);
  debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (length, result=%d)", length);
  return length;
}
