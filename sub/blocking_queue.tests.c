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
  free(queue);  // 释放分配的内存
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
  free(queue);  // 释放分配的内存
}

void test_pop() {
  printf("Test pop\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  blocking_queue_push(queue, 101);
  blocking_queue_push(queue, 202);
  blocking_queue_push(queue, 303);
  unsigned int value;  // 使用变量而不是未初始化的指针
  assert(blocking_queue_pop(queue, &value) == 0);  // 传递变量的地址
  assert(value == 101);
  assert(blocking_queue_length(queue) == 2);
  blocking_queue_destroy(queue);
  free(queue);  // 释放分配的内存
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
  free(queue);  // 释放分配的内存
}

void test_terminate1() {
  printf("Test terminate1: terminate block following pop\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  blocking_queue_terminate(queue);
  unsigned int value;
  assert(blocking_queue_pop(queue, &value) != 0);  // 第一次调用应该失败
  assert(blocking_queue_pop(queue, &value) != 0);  // 第二次调用应该失败
  assert(blocking_queue_pop(queue, &value) != 0);  // 第三次调用应该失败
  blocking_queue_destroy(queue);
  free(queue);
}

void* blocking_pop_thread(void* arg) {
  ThreadData* data = (ThreadData*)arg;
  BlockingQueueT* queue = (BlockingQueueT*)data->queue;  // 转换为具体类型
  unsigned int value;
  // 标记线程已准备好并开始等待
  data->ready = 1;
  // 从空队列中 pop，应该阻塞等待
  data->result = blocking_queue_pop(queue, &value);
  // return NULL to indicates thread execution success
  return NULL;
}

void test_terminate2() {
  printf("Test terminate2: terminate wakes up blocked thread\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  
  // 确保队列为空
  assert(blocking_queue_empty(queue));
  
  // 准备线程数据
  ThreadData data;
  data.queue = queue;  // 使用 void* 存储 BlockingQueueT*
  data.result = -1;    // 初始化为无效值
  data.ready = 0;
  
  // 创建工作线程，该线程会在空队列上阻塞等待
  pthread_t thread_blocking;
  int ret = pthread_create(&thread_blocking, NULL, blocking_pop_thread, &data);
  assert(ret == 0);
  
  // 等待线程准备好并开始等待
  // 使用简单的忙等待（在实际应用中可能需要更优雅的同步）
  while (data.ready == 0) {
    usleep(1000);  // 等待 1ms
  }
  
  // 给线程一点时间确保它已经进入等待状态
  usleep(5000);  // 等待 5ms
  
  // 现在调用 terminate，应该唤醒等待的线程
  blocking_queue_terminate(queue);
  
  // 等待线程完成
  ret = pthread_join(thread_blocking, NULL);
  assert(ret == 0);
  
  // 验证：线程应该被唤醒，并且 pop 返回非零（失败）
  // 根据规范，terminate 后 pop 应该失败并返回非零
  assert(data.result != 0);
  
  // 验证队列仍然为空（terminate 不会改变队列内容）
  assert(blocking_queue_empty(queue));
  
  // 清理
  blocking_queue_destroy(queue);
  free(queue);
}

void test_terminate3() {
  printf("Test terminate3: blocked thread is woken up by push\n");
  BlockingQueueT* queue = (BlockingQueueT*)malloc(sizeof(BlockingQueueT));
  assert(queue);
  blocking_queue_create(queue);
  
  // 确保队列为空
  assert(blocking_queue_empty(queue));
  
  // 准备线程数据
  ThreadData data;
  data.queue = queue;  // 使用 void* 存储 BlockingQueueT*
  data.result = -1;    // 初始化为无效值
  data.ready = 0;
  
  // 创建工作线程，该线程会在空队列上阻塞等待
  pthread_t thread_blocking;
  int ret = pthread_create(&thread_blocking, NULL, blocking_pop_thread, &data);
  assert(ret == 0);
  
  // 等待线程准备好并开始等待
  // 使用简单的忙等待（在实际应用中可能需要更优雅的同步）
  while (data.ready == 0) {
    usleep(1000);  // 等待 1ms
  }
  
  // 给线程一点时间确保它已经进入等待状态
  usleep(5000);  // 等待 5ms
  
  // 现在调用 push，应该唤醒等待的线程
  blocking_queue_push(queue, 101);
  
  // 等待线程完成
  ret = pthread_join(thread_blocking, NULL);
  assert(ret == 0);  // pthread_join 成功应该返回 0
 
  // 验证：线程应该被唤醒，并且 pop 成功返回 0
  // push 后队列有元素，pop 应该成功
  assert(data.result == 0);
  
  // 验证队列现在应该为空（元素已被弹出）
  assert(blocking_queue_empty(queue));
  
  // 清理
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
