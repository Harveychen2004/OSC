#ifndef _NON_BLOCKING_QUEUE_SET_H_
#define _NON_BLOCKING_QUEUE_SET_H_

#ifndef MAX_WAITING_THREADS
#define MAX_WAITING_THREADS 100  // 假设最多有 100 个线程在等待
#endif

#ifndef MAX_PRIORITY_LEVELS
#define MAX_PRIORITY_LEVELS 10  // 假设最多有 10 个优先级级别
#endif

#include "list.h"
#include <semaphore.h>
#include "blocking_queue.h"
#include "non_blocking_queue.h"


// 优先级队列结构体（基于阻塞队列）
// 包含多个子队列，每个子队列对应一个优先级级别
// 高优先级的元素会先被弹出
typedef struct PriorityQueue {
  unsigned int num_priority_levels; // 优先级队列的数量（优先级级别的数量）
  BlockingQueueT* queues[MAX_PRIORITY_LEVELS]; // 优先级队列数组
  sem_t sem;                        // 优先级队列自己的信号量，用于阻塞等待
  int terminated;                   // 表示优先级队列是否被终止
} PriorityQueueT;

// 非阻塞优先级队列结构体（基于非阻塞队列）
// 包含多个子队列，每个子队列对应一个优先级级别
// 高优先级的元素会先被弹出
// 用于 blocked_queue，避免阻塞 event_source_routine
typedef struct NonBlockingPriorityQueue {
  unsigned int num_priority_levels; // 优先级队列的数量（优先级级别的数量）
  NonBlockingQueueT* queues[MAX_PRIORITY_LEVELS]; // 优先级队列数组
} NonBlockingPriorityQueueT;

// 优先级类型：无符号整数，数值越小优先级越高（或根据实现而定）
typedef unsigned int PriorityT;

/* Standard interface, do not change*/
// 创建并初始化优先级队列
// 参数: priority_queue - 指向要初始化的队列结构体的指针
//      number_of_queues - 优先级队列的数量（优先级级别的数量）
void priority_queue_create(PriorityQueueT* priority_queue, unsigned int number_of_queues);

// 销毁优先级队列并释放所有资源
// 参数: queue - 要销毁的队列
void priority_queue_destroy(PriorityQueueT* queue);

// 向指定优先级的队列中推入一个值
// 参数: priority_queue - 目标优先级队列
//      level - 优先级级别
//      value - 要推入的值
void priority_queue_push(PriorityQueueT* priority_queue, PriorityT level, unsigned int value);

// 从优先级队列中弹出一个值（从最高优先级的非空队列中弹出）
// 参数: queue - 目标优先级队列
//      value - 用于存储弹出值的指针
// 返回: 0 如果成功弹出值，1 如果所有队列都为空
int priority_queue_pop(PriorityQueueT* queue, unsigned int* value);

// 检查优先级队列是否为空（所有子队列都为空）
// 参数: queue - 目标优先级队列
// 返回: 1 如果为空，0 如果不为空
int priority_queue_empty(PriorityQueueT* queue);

// 获取优先级队列的总长度（所有子队列的元素数量之和）
// 参数: queue - 目标优先级队列
// 返回: 队列中元素的总数量
int priority_queue_length(PriorityQueueT* queue);

// 终止优先级队列
// 唤醒所有等待的线程，使它们从 blocking_queue_pop 返回 0
// 参数: priority_queue - 要终止的队列
void priority_queue_terminate(PriorityQueueT* priority_queue);
/* End of standard interface */

/* You may add functions to the queue interface if required */

// 非阻塞地从优先级队列中弹出一个值
// 如果队列为空，立即返回 1，不阻塞
// 参数: queue - 目标优先级队列
//      value - 用于存储弹出值的指针
// 返回: 0 如果成功弹出值，1 如果队列为空
int priority_queue_try_pop(PriorityQueueT* queue, unsigned int* value);

// 非阻塞优先级队列接口（用于 blocked_queue）
// 创建并初始化非阻塞优先级队列
void non_blocking_priority_queue_create(NonBlockingPriorityQueueT* queue, unsigned int number_of_queues);

// 销毁非阻塞优先级队列并释放所有资源
void non_blocking_priority_queue_destroy(NonBlockingPriorityQueueT* queue);

// 向指定优先级的队列中推入一个值
void non_blocking_priority_queue_push(NonBlockingPriorityQueueT* queue, PriorityT level, unsigned int value);

// 从非阻塞优先级队列中弹出一个值（非阻塞）
// 返回: 0 如果成功弹出值，1 如果队列为空
int non_blocking_priority_queue_pop(NonBlockingPriorityQueueT* queue, unsigned int* value);

// 检查非阻塞优先级队列是否为空
int non_blocking_priority_queue_empty(NonBlockingPriorityQueueT* queue);

// 获取非阻塞优先级队列的总长度
int non_blocking_priority_queue_length(NonBlockingPriorityQueueT* queue);

#endif
