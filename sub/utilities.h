#ifndef _UTILITIES_H_
#define _UTILITIES_H_

#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdarg.h>

// malloc with check - abort if fails
void* checked_malloc(size_t size);
void checked_free(void* addr);

typedef struct {
  void* queue;
  int result;
  int ready;
} ThreadData;

void debug_mutex_lock(pthread_mutex_t* mutex, const char* format, ...);
void debug_mutex_unlock(pthread_mutex_t* mutex, const char* format, ...);
void debug_sem_wait(sem_t* sem, const char* format, ...);
void debug_sem_post(sem_t* sem, const char* format, ...);

#endif
