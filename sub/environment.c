#include "environment.h"
#include "simulator.h"
#include "utilities.h"
#include "evaluator.h"
#include "list.h"

#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>  
#include <time.h>

// 环境线程函数
// 每个环境线程执行指定次数的迭代，每次迭代创建一批进程并等待它们完成
// 参数: arg - 未使用（可以使用线程 ID，但当前实现不需要）
// 返回: NULL
void* terminating_routine(void* arg) {
	// 分配进程 ID 数组（用于存储每批创建的进程 ID）
	ProcessIdT* pids = (ProcessIdT*)checked_malloc(sizeof(ProcessIdT) * env_batch_size);
	assert(pids != NULL);

	// 执行指定次数的迭代
	for(unsigned int i = 0; i < env_iterations; i++) {
		// 创建一批进程
		for(unsigned int j = 0; j < env_batch_size; j++) {
			// 生成随机步数（1 到 20）
			// 注意：srand 应该在主线程中调用一次，这里使用线程 ID 作为种子的一部分
			int random_steps = (rand() % 20) + 1;
			// 创建进程（默认优先级为 0）
			ProcessIdT pid = simulator_create_process(evaluator_terminates_after(random_steps));
			pids[j] = pid;
		}
		
		// 等待所有进程完成
		for(unsigned int j = 0; j < env_batch_size; j++) {
			simulator_wait(pids[j]);
		}
	}
	
	// 释放进程 ID 数组
	checked_free(pids);
	return NULL;
}

void* blocking_routine(void* arg) {
	// 分配进程 ID 数组（用于存储每批创建的进程 ID）
	ProcessIdT* pids = (ProcessIdT*)checked_malloc(sizeof(ProcessIdT) * env_batch_size);
	assert(pids != NULL);

	// 执行指定次数的迭代
	for(unsigned int i = 0; i < env_iterations; i++) {
		// 创建一批进程
		for(unsigned int j = 0; j < env_batch_size; j++) {
			ProcessIdT pid = simulator_create_process(evaluator_blocking_terminates_after(5));
			pids[j] = pid;
		}
		
		// 等待所有进程完成
		for(unsigned int j = 0; j < env_batch_size; j++) {
			simulator_wait(pids[j]);
		}
	}
	
	// 释放进程 ID 数组
	checked_free(pids);	
	return NULL;
}

// 启动环境组件
// 创建指定数量的 CPU 线程，每个线程执行指定次数的迭代
// 每次迭代创建一批进程，然后等待它们完成
// 参数: thread_count - CPU 线程的数量
//      iterations - 每个线程执行的迭代次数
//      batch_size - 每批创建的进程数量
void environment_start(unsigned int thread_count_param,
		       unsigned int iterations_param,
		       unsigned int batch_size_param) {
	srand(time(NULL));

	// 保存参数到全局变量
	env_thread_count = thread_count_param;
	env_iterations = iterations_param;
	env_batch_size = batch_size_param;

	// 分配线程数组
	cpu_threads = (pthread_t*)checked_malloc(sizeof(pthread_t) * env_thread_count);
	io_threads = (pthread_t*)checked_malloc(sizeof(pthread_t) * env_thread_count);
	assert(cpu_threads != NULL);
	assert(io_threads != NULL);

	// 创建所有 CPU 线程
	for (unsigned int i = 0; i < env_thread_count; i++) {
		// 注意：terminating_routine 不需要参数，传递 NULL
		// 如果需要线程 ID，可以传递 &thread_ids[i]，但当前实现不需要
		int ret = pthread_create(&cpu_threads[i], NULL, terminating_routine, NULL);
		assert(ret == 0);
	}

	// 创建所有 I/O 线程
	for (unsigned int i = 0; i < env_thread_count; i++) {
		int ret = pthread_create(&io_threads[i], NULL, blocking_routine, NULL);
		assert(ret == 0);
	}
}

// 停止环境组件并清理资源
// 需要停止所有环境线程，等待它们完成，然后清理资源
void environment_stop() {
	// 等待所有 CPU 线程完成
	if(cpu_threads != NULL) {
		for(unsigned int i = 0; i < env_thread_count; i++) {
			pthread_join(cpu_threads[i], NULL);
		}
		// 释放线程数组
		checked_free(cpu_threads);
		cpu_threads = NULL;
	}

	// 等待所有 I/O 线程完成
	if(io_threads != NULL) {
		for(unsigned int i = 0; i < env_thread_count; i++) {
			pthread_join(io_threads[i], NULL);
		}
		// 释放线程数组
		checked_free(io_threads);
		io_threads = NULL;
	}

	// 重置全局变量
	env_thread_count = 0;
	env_iterations = 0;
	env_batch_size = 0;
}
