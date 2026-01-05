#ifndef _NON_BLOCKING_QUEUE_SET_H_
#define _NON_BLOCKING_QUEUE_SET_H_

#ifndef MAX_WAITING_THREADS
#define MAX_WAITING_THREADS 100
#endif

#ifndef MAX_PRIORITY_LEVELS
#define MAX_PRIORITY_LEVELS 10
#endif

#include "list.h"
#include <semaphore.h>
#include "blocking_queue.h"
#include "non_blocking_queue.h"

// priority queue with blocking sub-queues
typedef struct PriorityQueue {
  unsigned int num_priority_levels;
  BlockingQueueT* queues[MAX_PRIORITY_LEVELS];
  sem_t sem;
  int terminated;
} PriorityQueueT;

// non-blocking priority queue for blocked_queue
typedef struct NonBlockingPriorityQueue {
  unsigned int num_priority_levels;
  NonBlockingQueueT* queues[MAX_PRIORITY_LEVELS];
} NonBlockingPriorityQueueT;

typedef unsigned int PriorityT;

/* Standard interface, do not change*/
void priority_queue_create(PriorityQueueT* priority_queue, unsigned int number_of_queues);
void priority_queue_destroy(PriorityQueueT* queue);
void priority_queue_push(PriorityQueueT* priority_queue, PriorityT level, unsigned int value);
int priority_queue_pop(PriorityQueueT* queue, unsigned int* value);
int priority_queue_empty(PriorityQueueT* queue);
int priority_queue_length(PriorityQueueT* queue);
void priority_queue_terminate(PriorityQueueT* priority_queue);
/* End of standard interface */

/* You may add functions to the queue interface if required */

int priority_queue_try_pop(PriorityQueueT* queue, unsigned int* value);
void non_blocking_priority_queue_create(NonBlockingPriorityQueueT* queue, unsigned int number_of_queues);
void non_blocking_priority_queue_destroy(NonBlockingPriorityQueueT* queue);
void non_blocking_priority_queue_push(NonBlockingPriorityQueueT* queue, PriorityT level, unsigned int value);
int non_blocking_priority_queue_pop(NonBlockingPriorityQueueT* queue, unsigned int* value);
int non_blocking_priority_queue_empty(NonBlockingPriorityQueueT* queue);
int non_blocking_priority_queue_length(NonBlockingPriorityQueueT* queue);

#endif
