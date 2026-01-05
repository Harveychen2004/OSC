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

pthread_t* cpu_threads;
pthread_t* io_threads;
unsigned int env_thread_count;
unsigned int env_iterations;
unsigned int env_batch_size;

// environment thread routine - create processes and wait for them
void* terminating_routine(void* arg) {
	ProcessIdT* pids = (ProcessIdT*)checked_malloc(sizeof(ProcessIdT) * env_batch_size);
	assert(pids != NULL);

	for(unsigned int i = 0; i < env_iterations; i++) {
		for(unsigned int j = 0; j < env_batch_size; j++) {
			int random_steps = (rand() % 20) + 1;
			ProcessIdT pid = simulator_create_process(evaluator_terminates_after(random_steps));
			pids[j] = pid;
		}
		
		for(unsigned int j = 0; j < env_batch_size; j++) {
			simulator_wait(pids[j]);
		}
	}
	
	checked_free(pids);
	return NULL;
}

void* blocking_routine(void* arg) {
	ProcessIdT* pids = (ProcessIdT*)checked_malloc(sizeof(ProcessIdT) * env_batch_size);
	assert(pids != NULL);

	for(unsigned int i = 0; i < env_iterations; i++) {
		for(unsigned int j = 0; j < env_batch_size; j++) {
			ProcessIdT pid = simulator_create_process(evaluator_blocking_terminates_after(5));
			pids[j] = pid;
		}
		
		for(unsigned int j = 0; j < env_batch_size; j++) {
			simulator_wait(pids[j]);
		}
	}
	
	checked_free(pids);	
	return NULL;
}

// start environment - create CPU and IO threads
void environment_start(unsigned int thread_count_param,
		       unsigned int iterations_param,
		       unsigned int batch_size_param) {
	srand(time(NULL));

	env_thread_count = thread_count_param;
	env_iterations = iterations_param;
	env_batch_size = batch_size_param;

	cpu_threads = (pthread_t*)checked_malloc(sizeof(pthread_t) * env_thread_count);
	io_threads = (pthread_t*)checked_malloc(sizeof(pthread_t) * env_thread_count);
	assert(cpu_threads != NULL);
	assert(io_threads != NULL);

	// create CPU threads
	for (unsigned int i = 0; i < env_thread_count; i++) {
		int ret = pthread_create(&cpu_threads[i], NULL, terminating_routine, NULL);
		if (ret != 0) {
			char thread_name[64];
			snprintf(thread_name, sizeof(thread_name), "CPU thread %u", i);
			log_pthread_create_error(ret, thread_name);
			// cleanup already created threads
			for (unsigned int j = 0; j < i; j++) {
				pthread_cancel(cpu_threads[j]);
				pthread_join(cpu_threads[j], NULL);
			}
			checked_free(cpu_threads);
			checked_free(io_threads);
			cpu_threads = NULL;
			io_threads = NULL;
			abort();
		}
	}

	// create IO threads
	for (unsigned int i = 0; i < env_thread_count; i++) {
		int ret = pthread_create(&io_threads[i], NULL, blocking_routine, NULL);
		if (ret != 0) {
			char thread_name[64];
			snprintf(thread_name, sizeof(thread_name), "IO thread %u", i);
			log_pthread_create_error(ret, thread_name);
			// cleanup CPU threads
			for (unsigned int j = 0; j < env_thread_count; j++) {
				pthread_cancel(cpu_threads[j]);
				pthread_join(cpu_threads[j], NULL);
			}
			// cleanup already created IO threads
			for (unsigned int j = 0; j < i; j++) {
				pthread_cancel(io_threads[j]);
				pthread_join(io_threads[j], NULL);
			}
			checked_free(cpu_threads);
			checked_free(io_threads);
			cpu_threads = NULL;
			io_threads = NULL;
			abort();
		}
	}
}

void environment_stop() {
	if(cpu_threads != NULL) {
		for(unsigned int i = 0; i < env_thread_count; i++) {
			pthread_join(cpu_threads[i], NULL);
		}
		checked_free(cpu_threads);
		cpu_threads = NULL;
	}

	if(io_threads != NULL) {
		for(unsigned int i = 0; i < env_thread_count; i++) {
			pthread_join(io_threads[i], NULL);
		}
		checked_free(io_threads);
		io_threads = NULL;
	}

	env_thread_count = 0;
	env_iterations = 0;
	env_batch_size = 0;
}
