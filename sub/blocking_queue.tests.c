#include "blocking_queue.h"
#include "utilities.h"

#include <assert.h>
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

void test_success_example() {
  // Example of a simple successful test
  assert(0 == 0);
}

void test_empty_creation_destruction() {
  printf("Test empty creation/destruction\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  assert(blocking_queue_empty(queue));
  assert(blocking_queue_length(queue) == 0);
  blocking_queue_destroy(queue);
  free(queue);
}

void test_push() {
  printf("Test push\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  blocking_queue_push(queue, 101);
  assert(!blocking_queue_empty(queue));
  assert(blocking_queue_length(queue) == 1);
  blocking_queue_push(queue, 202);
  assert(blocking_queue_length(queue) == 2);
  blocking_queue_destroy(queue);
  free(queue);
}

void test_pop() {
  printf("Test pop\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  blocking_queue_push(queue, 101);
  blocking_queue_push(queue, 202);
  blocking_queue_push(queue, 303);
  unsigned int value;
  assert(blocking_queue_pop(queue, &value) == 0);
  assert(value == 101);
  assert(blocking_queue_length(queue) == 2);
  blocking_queue_destroy(queue);
  free(queue);
}

void test_queue_length() {
  printf("Test queue length\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  blocking_queue_push(queue, 101);
  blocking_queue_push(queue, 202);
  blocking_queue_push(queue, 303);
  assert(blocking_queue_length(queue) == 3);
  blocking_queue_destroy(queue);
  free(queue);
}

void test_terminate1() {
  printf("Test terminate1: terminate block following pop\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  blocking_queue_terminate(queue);
  unsigned int value;
  assert(blocking_queue_pop(queue, &value) != 0);
  assert(blocking_queue_pop(queue, &value) != 0);
  assert(blocking_queue_pop(queue, &value) != 0);
  blocking_queue_destroy(queue);
  free(queue);
}

void* blocking_pop_thread(void* arg) {
  ThreadData* data = (ThreadData*)arg;
  BlockingQueueT* queue = (BlockingQueueT*)data->queue;
  unsigned int value;
  data->ready = 1;
  data->result = blocking_queue_pop(queue, &value);
  // return NULL to indicates thread execution success
  return NULL;
}

void test_terminate2() {
  printf("Test terminate2: terminate wakes up blocked thread\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  
  assert(blocking_queue_empty(queue));
  
  ThreadData data;
  data.queue = queue;
  data.result = -1;
  data.ready = 0;
  
  pthread_t thread_blocking;
  int ret = pthread_create(&thread_blocking, NULL, blocking_pop_thread, &data);
  assert(ret == 0);
  
  while (data.ready == 0) {
    usleep(1000);
  }
  
  usleep(5000);
  
  blocking_queue_terminate(queue);
  
  ret = pthread_join(thread_blocking, NULL);
  assert(ret == 0);
  
  assert(data.result != 0);
  assert(blocking_queue_empty(queue));
  blocking_queue_destroy(queue);
  free(queue);
}

void test_terminate3() {
  printf("Test terminate3: blocked thread is woken up by push\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  
  assert(blocking_queue_empty(queue));
  
  ThreadData data;
  data.queue = queue;
  data.result = -1;
  data.ready = 0;
  
  pthread_t thread_blocking;
  int ret = pthread_create(&thread_blocking, NULL, blocking_pop_thread, &data);
  assert(ret == 0);
  
  while (data.ready == 0) {
    usleep(1000);
  }
  
  usleep(5000);
  
  blocking_queue_push(queue, 101);
  
  ret = pthread_join(thread_blocking, NULL);
  assert(ret == 0);
 
  assert(data.result == 0);
  assert(blocking_queue_empty(queue));
  blocking_queue_destroy(queue);
  free(queue);
}

int main() {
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
