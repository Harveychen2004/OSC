#ifndef _ENVIRONMENT_H_
#define _ENVIRONMENT_H_

#include <pthread.h>

static pthread_t* cpu_threads;
static pthread_t* io_threads;
static unsigned int env_thread_count;  // 环境线程数量（避免与参数名冲突）
static unsigned int env_iterations;     // 每个线程的迭代次数
static unsigned int env_batch_size;     // 每批创建的进程数量


// 启动环境组件
// 环境组件模拟"外部世界"，向模拟器发送创建进程和等待进程的请求
// 参数: thread_count - 环境线程的数量
//      iterations - 每个线程执行的迭代次数
//      batch_size - 每批创建的进程数量
void environment_start(unsigned int thread_count,
		       unsigned int iterations,
		       unsigned int batch_size);

// 停止环境组件并清理资源
// 需要停止所有环境线程，等待它们完成
void environment_stop();

void* terminating_routine(void* arg);

void* blocking_routine(void* arg);

#endif
