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
#include <errno.h>
#include <string.h>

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

// 启动环境组件
// 创建指定数量的环境线程，每个线程执行指定次数的迭代
// 每次迭代创建一批进程，然后等待它们完成
// 参数: thread_count - 环境线程的数量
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
	threads = (pthread_t*)checked_malloc(sizeof(pthread_t) * env_thread_count);
	
	// 创建所有环境线程
	unsigned int threads_created = 0;  // 跟踪成功创建的线程数量
	for(unsigned int i = 0; i < env_thread_count; i++) {
		// 注意：terminating_routine 不需要参数，传递 NULL
		// 如果需要线程 ID，可以传递 &thread_ids[i]，但当前实现不需要
		int ret = pthread_create(&threads[i], NULL, terminating_routine, NULL);
		if (ret != 0) {
			// pthread_create 失败，通常是系统资源限制（EAGAIN）
			// 打印详细的错误信息
			fprintf(stderr, "\nError: Failed to create environment thread %u/%u\n", i, env_thread_count);
			fprintf(stderr, "  Error code: %d (%s)\n", ret, strerror(ret));
			fprintf(stderr, "  Successfully created: %u threads\n", threads_created);
			fprintf(stderr, "\nThis is likely due to system resource limits:\n");
			fprintf(stderr, "  - Thread limit per process/user\n");
			fprintf(stderr, "  - Process limit per user\n");
			fprintf(stderr, "  - Memory limit (each thread needs stack space)\n");
			fprintf(stderr, "\nSuggestions:\n");
			fprintf(stderr, "  1. Reduce the number of environment threads in the test\n");
			fprintf(stderr, "  2. Check system limits: ulimit -u (max processes)\n");
			fprintf(stderr, "  3. Check available memory\n");
			
			// 更新实际创建的线程数量
			env_thread_count = threads_created;
			
			// 注意：已创建的线程会继续运行，environment_stop 会等待它们完成
			// 不需要取消它们，让它们自然完成
			
			// 使用断言失败，但提供更清晰的错误信息
			assert(ret == 0 && "pthread_create failed - system resource limit reached");
		}
		threads_created++;  // 成功创建，增加计数
	}
}

// 停止环境组件并清理资源
// 需要停止所有环境线程，等待它们完成，然后清理资源
void environment_stop() {
	// 等待所有环境线程完成
	if(threads != NULL) {
		for(unsigned int i = 0; i < env_thread_count; i++) {
			pthread_join(threads[i], NULL);
		}
		// 释放线程数组
		checked_free(threads);
		threads = NULL;
	}
	
	// 重置全局变量
	env_thread_count = 0;
	env_iterations = 0;
	env_batch_size = 0;
}
