#include "non_blocking_queue.h"
#include "utilities.h"

#include <assert.h>
#include <stdio.h>

// create non-blocking queue
void non_blocking_queue_create(NonBlockingQueueT* queue) {
  assert(queue);
  queue->list_ptr = list_create();
  pthread_mutex_init(&queue->mutex, NULL);
}

void non_blocking_queue_destroy(NonBlockingQueueT* queue) {
  assert(queue);
  list_destroy(queue->list_ptr);
  pthread_mutex_destroy(&queue->mutex);
}

void non_blocking_queue_push(NonBlockingQueueT* queue, unsigned int value) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "non_blocking_queue->mutex (push, value=%u)", value);
  list_append(queue->list_ptr, value);
  debug_mutex_unlock(&queue->mutex, "non_blocking_queue->mutex (push, value=%u)", value);
}

// pop from queue - returns 0 on success, 1 if empty
int non_blocking_queue_pop(NonBlockingQueueT* queue, unsigned int* value) {
  assert(queue);
  assert(value);
  debug_mutex_lock(&queue->mutex, "non_blocking_queue->mutex (pop)");
  if (list_empty(queue->list_ptr)) {
    debug_mutex_unlock(&queue->mutex, "non_blocking_queue->mutex (pop, empty)");
    return 1;
  }
  *value = list_pop_front(queue->list_ptr);
  debug_mutex_unlock(&queue->mutex, "non_blocking_queue->mutex (pop, value=%u)", *value);
  return 0;
}

int non_blocking_queue_empty(NonBlockingQueueT* queue) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "non_blocking_queue->mutex (empty)");
  int empty = list_empty(queue->list_ptr);
  debug_mutex_unlock(&queue->mutex, "non_blocking_queue->mutex (empty, result=%d)", empty);
  return empty;
}

int non_blocking_queue_length(NonBlockingQueueT* queue) {
  assert(queue);
  debug_mutex_lock(&queue->mutex, "non_blocking_queue->mutex (length)");
  int length = list_length(queue->list_ptr);
  debug_mutex_unlock(&queue->mutex, "non_blocking_queue->mutex (length, result=%d)", length);
  return length;
}
