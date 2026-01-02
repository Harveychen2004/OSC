#ifndef _NON_BLOCKING_QUEUE_H_
#define _NON_BLOCKING_QUEUE_H_

#include "list.h"
#include <pthread.h>

// 非阻塞队列结构体
// 当队列为空时，pop 操作立即返回失败，不会阻塞
typedef struct NonBlockingQueue {
  ListT* list_ptr;        // 指向链表（哨兵节点）的指针
  pthread_mutex_t mutex;  // 互斥锁，保护队列操作的线程安全
  int remove_me;          // Added to silence empty structure compiler warning
} NonBlockingQueueT;

// 创建并初始化非阻塞队列
// 参数: queue - 指向要初始化的队列结构体的指针
void non_blocking_queue_create(NonBlockingQueueT* queue);

// 销毁非阻塞队列并释放所有资源
// 参数: queue - 要销毁的队列
void non_blocking_queue_destroy(NonBlockingQueueT* queue);

// 向队列中推入一个值（非阻塞）
// 参数: queue - 目标队列
//      value - 要推入的值
void non_blocking_queue_push(NonBlockingQueueT* queue, unsigned int value);

// 从队列中弹出一个值（非阻塞）
// 如果队列为空，立即返回非零值（失败），不会阻塞
// 参数: queue - 目标队列
//      value - 用于存储弹出值的指针
// 返回: 0 如果成功弹出值并存储在 *value 中，非零值（1）如果队列为空
int non_blocking_queue_pop(NonBlockingQueueT* queue, unsigned int* value);

// 检查队列是否为空
// 参数: queue - 目标队列
// 返回: 1 如果为空，0 如果不为空
int non_blocking_queue_empty(NonBlockingQueueT* queue);

// 获取队列长度
// 参数: queue - 目标队列
// 返回: 队列中元素的数量
int non_blocking_queue_length(NonBlockingQueueT* queue);

#endif
