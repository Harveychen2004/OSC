#include "utilities.h"
#include "logger.h"

#include <assert.h>
#include <stdio.h>
#include <pthread.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>

// malloc with check - abort if fails
void* checked_malloc(size_t size) {
  void* result = malloc(size);
  if(!result) abort();
  return result;
}

void checked_free(void* addr) {
  assert(addr);
  free(addr);
}

// debug mutex lock with logging
void debug_mutex_lock(pthread_mutex_t* mutex, const char* format, ...) {
  assert(mutex);
  char context[256];
  va_list args;
  va_start(args, format);
  vsnprintf(context, sizeof(context), format, args);
  va_end(args);
  
  char msg[512];
  pthread_t tid = pthread_self();
  snprintf(msg, sizeof(msg), "[TID:%lu] LOCK: attempting to acquire mutex (%s)", (unsigned long)tid, context);
  debug_write(msg);
  pthread_mutex_lock(mutex);
  snprintf(msg, sizeof(msg), "[TID:%lu] LOCK: acquired mutex (%s)", (unsigned long)tid, context);
  debug_write(msg);
}

void debug_mutex_unlock(pthread_mutex_t* mutex, const char* format, ...) {
  assert(mutex);
  char context[256];
  va_list args;
  va_start(args, format);
  vsnprintf(context, sizeof(context), format, args);
  va_end(args);
  
  char msg[512];
  pthread_t tid = pthread_self();
  snprintf(msg, sizeof(msg), "[TID:%lu] UNLOCK: releasing mutex (%s)", (unsigned long)tid, context);
  debug_write(msg);
  pthread_mutex_unlock(mutex);
  snprintf(msg, sizeof(msg), "[TID:%lu] UNLOCK: released mutex (%s)", (unsigned long)tid, context);
  debug_write(msg);
}

void debug_sem_wait(sem_t* sem, const char* format, ...) {
  assert(sem);
  char context[256];
  va_list args;
  va_start(args, format);
  vsnprintf(context, sizeof(context), format, args);
  va_end(args);
  
  char msg[512];
  pthread_t tid = pthread_self();
  snprintf(msg, sizeof(msg), "[TID:%lu] SEM_WAIT: waiting for semaphore (%s)", (unsigned long)tid, context);
  debug_write(msg);
  sem_wait(sem);
  snprintf(msg, sizeof(msg), "[TID:%lu] SEM_WAIT: acquired semaphore (%s)", (unsigned long)tid, context);
  debug_write(msg);
}

void debug_sem_post(sem_t* sem, const char* format, ...) {
  assert(sem);
  char context[256];
  va_list args;
  va_start(args, format);
  vsnprintf(context, sizeof(context), format, args);
  va_end(args);
  
  char msg[512];
  pthread_t tid = pthread_self();
  snprintf(msg, sizeof(msg), "[TID:%lu] SEM_POST: posting semaphore (%s)", (unsigned long)tid, context);
  debug_write(msg);
  sem_post(sem);
  snprintf(msg, sizeof(msg), "[TID:%lu] SEM_POST: posted semaphore (%s)", (unsigned long)tid, context);
  debug_write(msg);
}

// log pthread_create error
void log_pthread_create_error(int ret, const char* thread_name) {
  char msg[512];
  snprintf(msg, sizeof(msg), "ERROR: Failed to create %s thread: %s (system resource limit reached)", thread_name, strerror(ret));
  logger_write(msg);
}

// check pthread_create result and log error if failed, then abort
void checked_pthread_create(pthread_t* thread, const pthread_attr_t* attr, void* (*start_routine)(void*), void* arg, const char* thread_name) {
  int ret = pthread_create(thread, attr, start_routine, arg);
  if (ret != 0) {
    log_pthread_create_error(ret, thread_name);
    abort();
  }
}
