#include "blocking_queue.h"
#include "utilities.h"

#include <assert.h>

// terminate queue and wake up all waiting threads
void blocking_queue_terminate(BlockingQueueT* queue) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (terminate)");
  queue->terminated = 1;
  debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (terminate)");
  
  for (int i = 0; i < MAX_WAITING_THREADS; i++) {
    debug_sem_post(&queue->sem, "blocking_queue->sem (terminate, %d/%d)", i+1, MAX_WAITING_THREADS);
  }
}

// create and init blocking queue
void blocking_queue_create(BlockingQueueT* queue) {
  assert(queue);
  queue->list_ptr = list_create();
  pthread_mutex_init(&queue->mutex, NULL);
  sem_init(&queue->sem, 0, 0);
  queue->terminated = 0;
}

void blocking_queue_destroy(BlockingQueueT* queue) {
  assert(queue);
  list_destroy(queue->list_ptr);
  pthread_mutex_destroy(&queue->mutex);
  sem_destroy(&queue->sem);
}

// push value to queue (non-blocking)
void blocking_queue_push(BlockingQueueT* queue, unsigned int value) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (push, value=%u)", value);
  list_append(queue->list_ptr, value);
  debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (push, value=%u)", value);
  
  debug_sem_post(&queue->sem, "blocking_queue->sem (push, value=%u)", value);
}

// pop value from queue (blocking) - returns 0 on success, 1 if terminated
int blocking_queue_pop(BlockingQueueT* queue, unsigned int* value) {
  assert(queue);
  assert(value);
  
  debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (pop, check)");
  if (queue->terminated) {
    debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, terminated)");
    return 1;
  }
  
  if (!list_empty(queue->list_ptr)) {
    *value = list_pop_front(queue->list_ptr);
    debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, immediate, value=%u)", *value);
    return 0;
  }
  
  debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, before wait)");
  
  // loop until we can pop or queue terminated
  while (1) {
    debug_sem_wait(&queue->sem, "blocking_queue->sem (pop)");
    
    debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (pop, after wait)");
    if (queue->terminated) {
      debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, terminated after wait)");
      return 1;
    }
    
    if (!list_empty(queue->list_ptr)) {
      *value = list_pop_front(queue->list_ptr);
      debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, after wait, value=%u)", *value);
      return 0;
    }
    
    debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (pop, empty after wait)");
  }
}

int blocking_queue_empty(BlockingQueueT* queue) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (empty)");
  int empty = list_empty(queue->list_ptr);
  debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (empty, result=%d)", empty);
  return empty;
}

int blocking_queue_length(BlockingQueueT* queue) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "blocking_queue->mutex (length)");
  int length = list_length(queue->list_ptr);
  debug_mutex_unlock(&queue->mutex, "blocking_queue->mutex (length, result=%d)", length);
  return length;
}
