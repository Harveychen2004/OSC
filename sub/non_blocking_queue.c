#include "non_blocking_queue.h"
#include "utilities.h"

#include <assert.h>
#include <stdio.h>

// 创建并初始化非阻塞队列
// 需要初始化互斥锁等同步原语
void non_blocking_queue_create(NonBlockingQueueT* queue) {
  assert(queue);
  // 创建链表（哨兵节点）
  queue->list_ptr = list_create();
  // 初始化互斥锁，保护队列操作的线程安全
  pthread_mutex_init(&queue->mutex, NULL);
}

// 销毁非阻塞队列并释放所有资源
// 需要销毁互斥锁等同步原语
void non_blocking_queue_destroy(NonBlockingQueueT* queue) {
  assert(queue);
  // 销毁链表
  list_destroy(queue->list_ptr);
  // 销毁互斥锁
  pthread_mutex_destroy(&queue->mutex);
  // 注意：不在这里 free(queue)，由调用者负责释放结构体本身
}

// 向队列中推入一个值（非阻塞）
// 需要线程安全地添加元素
void non_blocking_queue_push(NonBlockingQueueT* queue, unsigned int value) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "non_blocking_queue->mutex (push, value=%u)", value);
  list_append(queue->list_ptr, value);
  debug_mutex_unlock(&queue->mutex, "non_blocking_queue->mutex (push, value=%u)", value);
}

// 从队列中弹出一个值（非阻塞）
// 如果队列为空，立即返回非零值（失败），不会阻塞
// 返回: 0 如果成功弹出值并存储在 *value 中，非零值（1）如果队列为空
int non_blocking_queue_pop(NonBlockingQueueT* queue, unsigned int* value) {
  assert(queue);
  assert(value);
  debug_mutex_lock(&queue->mutex, "non_blocking_queue->mutex (pop)");
  // 直接调用 list_empty，因为已经在锁内了（避免死锁）
  if (list_empty(queue->list_ptr)) {
    debug_mutex_unlock(&queue->mutex, "non_blocking_queue->mutex (pop, empty)");
    return 1;  // 队列为空，返回非零值（失败）
  }
  *value = list_pop_front(queue->list_ptr);
  debug_mutex_unlock(&queue->mutex, "non_blocking_queue->mutex (pop, value=%u)", *value);
  return 0;  // 成功弹出值，返回 0
}

// 检查队列是否为空
int non_blocking_queue_empty(NonBlockingQueueT* queue) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "non_blocking_queue->mutex (empty)");
  int empty = list_empty(queue->list_ptr);
  debug_mutex_unlock(&queue->mutex, "non_blocking_queue->mutex (empty, result=%d)", empty);
  return empty;
}

// 获取队列长度
int non_blocking_queue_length(NonBlockingQueueT* queue) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "non_blocking_queue->mutex (length)");
  int length = list_length(queue->list_ptr);
  debug_mutex_unlock(&queue->mutex, "non_blocking_queue->mutex (length, result=%d)", length);
  return length;
}
