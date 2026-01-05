#ifndef _UTILITIES_H_
#define _UTILITIES_H_

#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdarg.h>

// 带检查的内存分配函数
// 如果分配失败会调用 abort() 终止程序
// 参数: size - 要分配的内存大小（字节）
// 返回: 指向分配内存的指针（不会返回 NULL）
void* checked_malloc(size_t size);

// 带检查的内存释放函数
// 参数: addr - 要释放的内存地址（不能为 NULL）
void checked_free(void* addr);

// 通用的线程数据结构
// 用于在线程测试中传递数据
// 可以存储队列指针、操作结果和线程状态标志
typedef struct {
  void* queue;      // 队列指针（可以是 BlockingQueueT*、NonBlockingQueueT* 等）
  int result;       // 存储操作的返回值（如 pop 的结果）
  int ready;        // 表示线程已准备好并开始等待的标志
} ThreadData;

// 带调试日志的互斥锁加锁函数
// 参数: mutex - 要加锁的互斥锁指针
//      format - 格式化字符串（类似 printf）
//      ... - 可变参数（用于格式化字符串）
void debug_mutex_lock(pthread_mutex_t* mutex, const char* format, ...);

// 带调试日志的互斥锁解锁函数
// 参数: mutex - 要解锁的互斥锁指针
//      format - 格式化字符串（类似 printf）
//      ... - 可变参数（用于格式化字符串）
void debug_mutex_unlock(pthread_mutex_t* mutex, const char* format, ...);

// 带调试日志的信号量等待函数
// 参数: sem - 要等待的信号量指针
//      format - 格式化字符串（类似 printf）
//      ... - 可变参数（用于格式化字符串）
void debug_sem_wait(sem_t* sem, const char* format, ...);

// 带调试日志的信号量发送函数
// 参数: sem - 要发送的信号量指针
//      format - 格式化字符串（类似 printf）
//      ... - 可变参数（用于格式化字符串）
void debug_sem_post(sem_t* sem, const char* format, ...);

#endif
