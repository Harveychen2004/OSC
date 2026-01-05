#include "priority_queue.h"
#include "utilities.h"

#include <assert.h>
#include <stdio.h>
#include <unistd.h>

// void test_failure_example() {
//   // Example of a simple failing test
//   assert(1 == 0);
// }

void test_success_example() {
  // Example of a simple successful test
  assert(0 == 0);
}

void test_empty_creation_destruction() {
  printf("Test empty creation/destruction\n");
  PriorityQueueT* queue = (PriorityQueueT*)checked_malloc(sizeof(PriorityQueueT));
  priority_queue_create(queue, MAX_PRIORITY_LEVELS);
  assert(priority_queue_empty(queue));
  assert(priority_queue_length(queue) == 0);
  priority_queue_destroy(queue);
  checked_free(queue);
}

void test_push() {
  printf("Test push\n");
  PriorityQueueT* queue = (PriorityQueueT*)checked_malloc(sizeof(PriorityQueueT));
  priority_queue_create(queue, MAX_PRIORITY_LEVELS);

  priority_queue_push(queue, 0, 101);
  assert(!priority_queue_empty(queue));
  assert(priority_queue_length(queue) == 1);

  priority_queue_push(queue, 1, 202);
  assert(priority_queue_length(queue) == 2);

  priority_queue_destroy(queue);
  checked_free(queue);
}

void test_pop() {
  printf("Test pop\n");
  PriorityQueueT* queue = (PriorityQueueT*)checked_malloc(sizeof(PriorityQueueT));
  priority_queue_create(queue, MAX_PRIORITY_LEVELS);

  priority_queue_push(queue, 2, 201);
  priority_queue_push(queue, 1, 101);
  priority_queue_push(queue, 1, 102);

  unsigned int value;
  assert(priority_queue_pop(queue, &value) == 0);
  assert(value == 101);
  assert(priority_queue_length(queue) == 2);

  assert(priority_queue_pop(queue, &value) == 0);
  assert(value == 102);
  assert(priority_queue_length(queue) == 1);

  assert(priority_queue_pop(queue, &value) == 0);
  assert(value == 201);
  assert(priority_queue_length(queue) == 0);

  assert(priority_queue_pop(queue, &value) == 1);

  priority_queue_destroy(queue);
  checked_free(queue);
}

void test_queue_length() {
  printf("Test queue length\n");
  PriorityQueueT* queue = (PriorityQueueT*)checked_malloc(sizeof(PriorityQueueT));
  priority_queue_create(queue, MAX_PRIORITY_LEVELS);
  assert(priority_queue_length(queue) == 0);
  priority_queue_push(queue, 0, 101);
  assert(priority_queue_length(queue) == 1);
  priority_queue_push(queue, 1, 202);
  assert(priority_queue_length(queue) == 2);
  priority_queue_destroy(queue);
  checked_free(queue);
}

void test_terminate1() {
  printf("Test terminate1: terminate block following pop\n");
  PriorityQueueT* queue = (PriorityQueueT*)checked_malloc(sizeof(PriorityQueueT));
  assert(queue);
  priority_queue_create(queue, MAX_PRIORITY_LEVELS);
  priority_queue_terminate(queue);

  unsigned int value;
  assert(priority_queue_pop(queue, &value) != 0);
  assert(priority_queue_pop(queue, &value) != 0);
  assert(priority_queue_pop(queue, &value) != 0);

  priority_queue_destroy(queue);
  checked_free(queue);
}

void* priority_queue_pop_thread(void* arg) {
  ThreadData* data = (ThreadData*)arg;
  PriorityQueueT* queue = (PriorityQueueT*)data->queue;
  unsigned int value;
  data->ready = 1;
  data->result = priority_queue_pop(queue, &value);
  // return NULL to indicates thread execution success
  return NULL;
}

void test_terminate2() {
  printf("Test terminate2: terminate wakes up blocked thread\n");
  PriorityQueueT* queue = (PriorityQueueT*)malloc(sizeof(PriorityQueueT));
  assert(queue);
  priority_queue_create(queue, MAX_PRIORITY_LEVELS);
  
  assert(priority_queue_empty(queue));
  
  ThreadData data;
  data.queue = queue;
  data.result = -1;
  data.ready = 0;
  
  pthread_t thread_blocking;
  int ret = pthread_create(&thread_blocking, NULL, priority_queue_pop_thread, &data);
  assert(ret == 0);
  
  while (data.ready == 0) {
    usleep(1000);
  }
  
  usleep(5000);
  
  priority_queue_terminate(queue);
  
  ret = pthread_join(thread_blocking, NULL);
  assert(ret == 0);
  
  assert(data.result != 0);
  assert(priority_queue_empty(queue));
  priority_queue_destroy(queue);
  checked_free(queue);
}

void test_terminate3() {
  printf("Test terminate3: blocked thread is woken up by push\n");
  PriorityQueueT* queue = (PriorityQueueT*)malloc(sizeof(PriorityQueueT));
  assert(queue);
  priority_queue_create(queue, MAX_PRIORITY_LEVELS);
  
  assert(priority_queue_empty(queue));
  
  ThreadData data;
  data.queue = queue;
  data.result = -1;
  data.ready = 0;
  
  pthread_t thread_blocking;
  int ret = pthread_create(&thread_blocking, NULL, priority_queue_pop_thread, &data);
  assert(ret == 0);
  
  while (data.ready == 0) {
    usleep(1000);
  }
  
  usleep(5000);
  
  priority_queue_push(queue, 0, 101);
  
  ret = pthread_join(thread_blocking, NULL);
  assert(ret == 0);
 
  assert(data.result == 0);
  priority_queue_destroy(queue);
  checked_free(queue);
}

int main() {
  // test_failure_example();
  test_success_example();
  test_empty_creation_destruction();
  test_push();
  test_pop();
  test_queue_length();
  test_terminate1();
  test_terminate2();
  test_terminate3();
  return 0;
}

