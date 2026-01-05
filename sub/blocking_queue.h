#ifndef _BLOCKING_QUEUE_H_
#define _BLOCKING_QUEUE_H_

#ifndef MAX_WAITING_THREADS
#define MAX_WAITING_THREADS 100
#endif

#include "list.h"
#include <pthread.h>
#include <semaphore.h>

// blocking queue - pop blocks when empty
typedef struct BlockingQueue {
  ListT* list_ptr;
  pthread_mutex_t mutex;
  sem_t sem;
  int terminated;
} BlockingQueueT;

void blocking_queue_create(BlockingQueueT* queue);
void blocking_queue_destroy(BlockingQueueT* queue);
void blocking_queue_push(BlockingQueueT* queue, unsigned int value);
int blocking_queue_pop(BlockingQueueT* queue, unsigned int* value);
int blocking_queue_empty(BlockingQueueT* queue);
int blocking_queue_length(BlockingQueueT* queue);
void blocking_queue_terminate(BlockingQueueT* queue);

#endif
