#include "priority_queue.h"
#include "utilities.h"

#include <assert.h>
#include <semaphore.h>
#include <stdio.h>
#include "non_blocking_queue.h"

// create priority queue with blocking sub-queues
void priority_queue_create(PriorityQueueT* queue, unsigned int number_of_queues) {
  assert(queue);
  assert(number_of_queues > 0);
  assert(number_of_queues <= MAX_PRIORITY_LEVELS);
  
  queue->num_priority_levels = number_of_queues;
  
  for (unsigned int i = 0; i < number_of_queues; i++) {
    queue->queues[i] = (BlockingQueueT*)checked_malloc(sizeof(BlockingQueueT));
    blocking_queue_create(queue->queues[i]);
  }
  
  for (unsigned int i = number_of_queues; i < MAX_PRIORITY_LEVELS; i++) {
    queue->queues[i] = NULL;
  }
  
  sem_init(&queue->sem, 0, 0);
  queue->terminated = 0;
}

void priority_queue_destroy(PriorityQueueT* queue) {
  assert(queue);
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    blocking_queue_destroy(queue->queues[i]);
    checked_free(queue->queues[i]);
  }
  sem_destroy(&queue->sem);
}

// push value to priority queue - wake up waiting threads
void priority_queue_push(PriorityQueueT* queue, PriorityT level, unsigned int value) {
  assert(queue);
  assert(level < queue->num_priority_levels);
  assert(value);
  blocking_queue_push(queue->queues[level], value);
  debug_sem_post(&queue->sem, "priority_queue->sem (push, level=%u, value=%u)", level, value);
}

// pop from priority queue - returns 0 on success, 1 if terminated
int priority_queue_pop(PriorityQueueT* queue, unsigned int *value) {
  assert(queue);
  assert(value);

  while (1) {
    // try pop from highest priority first
    for (int level = 0; level < queue->num_priority_levels; level++) {
      if (!blocking_queue_empty(queue->queues[level])) {
        if (blocking_queue_pop(queue->queues[level], value) == 0) {
          return 0;
        }
      }
    }
    
    if (queue->terminated) {
      return 1;
    }
    
    debug_sem_wait(&queue->sem, "priority_queue->sem (pop)");
    
    if (queue->terminated) {
      return 1;
    }
  }
}

int priority_queue_try_pop(PriorityQueueT* queue, unsigned int* value) {
  assert(queue);
  assert(value);

  for (int level = 0; level < queue->num_priority_levels; level++) {
    if (!blocking_queue_empty(queue->queues[level])) {
      if (blocking_queue_pop(queue->queues[level], value) == 0) {
        return 0;
      }
    }
  }
  
  return 1;
}

int priority_queue_empty(PriorityQueueT* queue) {
  assert(queue);
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    if (!blocking_queue_empty(queue->queues[i])) {
      return 0;
    }
  }
  return 1;
}

int priority_queue_length(PriorityQueueT* queue) {
  assert(queue);
  int length = 0;
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    length += blocking_queue_length(queue->queues[i]);
  }
  return length;
}

void priority_queue_terminate(PriorityQueueT* queue) {
  assert(queue);
  queue->terminated = 1;
  
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    blocking_queue_terminate(queue->queues[i]);
  }
  
  for (int i = 0; i < MAX_WAITING_THREADS; i++) {
    debug_sem_post(&queue->sem, "priority_queue->sem (terminate, %d/%d)", i+1, MAX_WAITING_THREADS);
  }
}

// non-blocking priority queue for blocked_queue

void non_blocking_priority_queue_create(NonBlockingPriorityQueueT* queue, unsigned int number_of_queues) {
  assert(queue);
  assert(number_of_queues > 0);
  assert(number_of_queues <= MAX_PRIORITY_LEVELS);
  
  queue->num_priority_levels = number_of_queues;
  
  for (unsigned int i = 0; i < number_of_queues; i++) {
    queue->queues[i] = (NonBlockingQueueT*)checked_malloc(sizeof(NonBlockingQueueT));
    non_blocking_queue_create(queue->queues[i]);
  }
  
  for (unsigned int i = number_of_queues; i < MAX_PRIORITY_LEVELS; i++) {
    queue->queues[i] = NULL;
  }
}

void non_blocking_priority_queue_destroy(NonBlockingPriorityQueueT* queue) {
  assert(queue);
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    non_blocking_queue_destroy(queue->queues[i]);
    checked_free(queue->queues[i]);
  }
}

void non_blocking_priority_queue_push(NonBlockingPriorityQueueT* queue, PriorityT level, unsigned int value) {
  assert(queue);
  assert(level < queue->num_priority_levels);
  assert(value);
  non_blocking_queue_push(queue->queues[level], value);
}

// pop from non-blocking priority queue - returns 0 on success, 1 if empty
int non_blocking_priority_queue_pop(NonBlockingPriorityQueueT* queue, unsigned int* value) {
  assert(queue);
  assert(value);

  for (int level = 0; level < queue->num_priority_levels; level++) {
    if (!non_blocking_queue_empty(queue->queues[level])) {
      if (non_blocking_queue_pop(queue->queues[level], value) == 0) {
        return 0;
      }
    }
  }
  
  return 1;
}

int non_blocking_priority_queue_empty(NonBlockingPriorityQueueT* queue) {
  assert(queue);
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    if (!non_blocking_queue_empty(queue->queues[i])) {
      return 0;
    }
  }
  return 1;
}

int non_blocking_priority_queue_length(NonBlockingPriorityQueueT* queue) {
  assert(queue);
  int length = 0;
  for (unsigned int i = 0; i < queue->num_priority_levels; i++) {
    length += non_blocking_queue_length(queue->queues[i]);
  }
  return length;
}
