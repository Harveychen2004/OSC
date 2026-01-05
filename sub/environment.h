#ifndef _ENVIRONMENT_H_
#define _ENVIRONMENT_H_

#include <pthread.h>

extern pthread_t* cpu_threads;
extern pthread_t* io_threads;
extern unsigned int env_thread_count;
extern unsigned int env_iterations;
extern unsigned int env_batch_size;

void environment_start(unsigned int thread_count,
		       unsigned int iterations,
		       unsigned int batch_size);
void environment_stop();

void* terminating_routine(void* arg);

void* blocking_routine(void* arg);

#endif
