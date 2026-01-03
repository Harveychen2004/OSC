#include "blocking_queue.h"
#include "utilities.h"

#include <assert.h>

// 终止队列：唤醒所有等待的线程
// 通过多次调用 sem_post 来唤醒所有等待的线程（最多唤醒 MAX_WAITING_THREADS 个）
#define MAX_WAITING_THREADS 1000  // 假设最多有 1000 个线程在等待
void blocking_queue_terminate(BlockingQueueT* queue) {
  assert(queue);
  pthread_mutex_lock(&queue->mutex);
  queue->terminated = 1;
  pthread_mutex_unlock(&queue->mutex);
  
  // 多次调用 sem_post 来唤醒所有等待的线程
  for (int i = 0; i < MAX_WAITING_THREADS; i++) {
    sem_post(&queue->sem);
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
  pthread_mutex_lock(&queue->mutex);
  list_append(queue->list_ptr, value);
  pthread_mutex_unlock(&queue->mutex);
  
  // 增加信号量，唤醒一个等待的线程
  sem_post(&queue->sem);
}

// 从队列中弹出一个值（阻塞）
// 如果队列为空，会阻塞等待直到有元素可弹出或队列被终止
// 返回: 0 如果成功弹出值，1 如果队列被终止
int blocking_queue_pop(BlockingQueueT* queue, unsigned int* value) {
  assert(queue);
  assert(value);
  
  // 先检查是否已终止
  pthread_mutex_lock(&queue->mutex);
  if (queue->terminated) {
    pthread_mutex_unlock(&queue->mutex);
    return 1;  // 返回 1 表示队列已终止
  }
  
  // 如果队列不为空，直接弹出
  // 注意：我们不需要等待信号量，因为元素已经存在
  if (!list_empty(queue->list_ptr)) {
    *value = list_pop_front(queue->list_ptr);
    pthread_mutex_unlock(&queue->mutex);
    return 0;  // 返回 0 表示成功
  }
  
  // 队列为空，需要等待
  pthread_mutex_unlock(&queue->mutex);
  
  // 等待信号量（如果队列为空，会阻塞在这里）
  sem_wait(&queue->sem);
  
  // 被唤醒后，检查是否因为终止而唤醒
  pthread_mutex_lock(&queue->mutex);
  if (queue->terminated) {
    pthread_mutex_unlock(&queue->mutex);
    return 1;  // 返回 1 表示队列已终止
  }
  
  // 正常弹出元素
  *value = list_pop_front(queue->list_ptr);
  pthread_mutex_unlock(&queue->mutex);
  return 0;  // 返回 0 表示成功
}

// 检查队列是否为空
int blocking_queue_empty(BlockingQueueT* queue) {
  assert(queue);
  pthread_mutex_lock(&queue->mutex);
  int empty = list_empty(queue->list_ptr);
  pthread_mutex_unlock(&queue->mutex);
  return empty;
}

// 获取队列长度
int blocking_queue_length(BlockingQueueT* queue) {
  assert(queue);
  pthread_mutex_lock(&queue->mutex);
  int length = list_length(queue->list_ptr);
  pthread_mutex_unlock(&queue->mutex);
  return length;
}
