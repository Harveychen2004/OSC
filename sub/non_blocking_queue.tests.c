#include "non_blocking_queue.h"
#include "utilities.h"

#include <assert.h>
#include <stdio.h>


void test_success_example() {
  // Example of a simple successful test
  assert(0 == 0);
}

// void test_failure_example() {
//   // Example of a simple failing test
//   assert(1 == 0);
// }

void test_empty_creation_destruction() {
  printf("Test empty creation/destruction\n");
  NonBlockingQueueT* queue = (NonBlockingQueueT*)malloc(sizeof(NonBlockingQueueT));
  assert(queue);
  non_blocking_queue_create(queue);
  assert(non_blocking_queue_empty(queue));
  assert(non_blocking_queue_length(queue) == 0);
  non_blocking_queue_destroy(queue);
  free(queue);
}

void test_push() {
  printf("Test push\n");
  NonBlockingQueueT* queue = (NonBlockingQueueT*)malloc(sizeof(NonBlockingQueueT));
  assert(queue);
  non_blocking_queue_create(queue);
  non_blocking_queue_push(queue, 101);
  assert(!non_blocking_queue_empty(queue));
  assert(non_blocking_queue_length(queue) == 1);
  non_blocking_queue_push(queue, 202);
  assert(non_blocking_queue_length(queue) == 2);
  non_blocking_queue_destroy(queue);
  free(queue);
}

void test_pop() {
  printf("Test pop\n");
  NonBlockingQueueT* queue = (NonBlockingQueueT*)malloc(sizeof(NonBlockingQueueT));
  assert(queue);
  non_blocking_queue_create(queue);
  non_blocking_queue_push(queue, 101);
  non_blocking_queue_push(queue, 202);
  non_blocking_queue_push(queue, 303);
  unsigned int value;
  assert(non_blocking_queue_pop(queue, &value) == 0);
  assert(value == 101);
  assert(non_blocking_queue_length(queue) == 2);
  non_blocking_queue_destroy(queue);
  free(queue);
}

void test_queue_length() {
  printf("Test queue length\n");
  NonBlockingQueueT* queue = (NonBlockingQueueT*)malloc(sizeof(NonBlockingQueueT));
  assert(queue);
  non_blocking_queue_create(queue);
  non_blocking_queue_push(queue, 101);
  non_blocking_queue_push(queue, 202);
  non_blocking_queue_push(queue, 303);
  assert(non_blocking_queue_length(queue) == 3);
  non_blocking_queue_destroy(queue);
  free(queue);
}


int main() {
  // test_failure_example();
  test_success_example();
  test_empty_creation_destruction();
  test_push();
  test_pop();
  test_queue_length();
  return 0;
}
