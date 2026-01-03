#ifndef _BLOCKING_QUEUE_H_
#define _BLOCKING_QUEUE_H_

#ifndef MAX_WAITING_THREADS
#define MAX_WAITING_THREADS 1000  // 假设最多有 1000 个线程在等待
#endif

#include "list.h"
#include <pthread.h>
#include <semaphore.h>

// 阻塞队列结构体
// 当队列为空时，pop 操作会阻塞等待，直到有元素可弹出
// 当队列被终止时，所有等待的线程会被唤醒
typedef struct BlockingQueue {
  ListT* list_ptr;        // 指向链表（哨兵节点）的指针
  pthread_mutex_t mutex;  // 互斥锁，保护队列操作的线程安全
  sem_t sem;              // 信号量，用于阻塞等待（跟踪元素数量）
  int terminated;         // 表示队列是否被终止
} BlockingQueueT;

// 创建并初始化阻塞队列
// 参数: queue - 指向要初始化的队列结构体的指针
void blocking_queue_create(BlockingQueueT* queue);

// 销毁阻塞队列并释放所有资源
// 参数: queue - 要销毁的队列
void blocking_queue_destroy(BlockingQueueT* queue);

// 向队列中推入一个值（非阻塞）
// 参数: queue - 目标队列
//      value - 要推入的值
void blocking_queue_push(BlockingQueueT* queue, unsigned int value);

// 从队列中弹出一个值（阻塞）
// 如果队列为空，会阻塞等待直到有元素可弹出或队列被终止
// 参数: queue - 目标队列
//      value - 用于存储弹出值的指针
// 返回: 0 如果成功弹出值，1 如果队列被终止
int blocking_queue_pop(BlockingQueueT* queue, unsigned int* value);

// 检查队列是否为空
// 参数: queue - 目标队列
// 返回: 1 如果为空，0 如果不为空
int blocking_queue_empty(BlockingQueueT* queue);

// 获取队列长度
// 参数: queue - 目标队列
// 返回: 队列中元素的数量
int blocking_queue_length(BlockingQueueT* queue);

// 终止队列
// 唤醒所有等待的线程，使它们从 blocking_queue_pop 返回非零（失败）
// 参数: queue - 要终止的队列
void blocking_queue_terminate(BlockingQueueT* queue);

#endif
