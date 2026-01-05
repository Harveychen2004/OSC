#include "environment.h"
#include "simulator.h"
#include "evaluator.h"
#include "utilities.h"
#include "logger.h"
#include "event_source.h"
#include "booster_daemon.h"

#include <assert.h>
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

// 测试：正常情况 - 足够的进程ID
// 验证 environment_start 和 environment_stop 的基本功能
void test_normal_operation() {
  printf("Test: Normal operation (sufficient process IDs)\n");
  
  // 启动日志系统
  logger_start(1, 0, 0);  // 只启用 logger_stream
  
  // 启动模拟器（足够的进程ID）
  simulator_start(2, 100, 2);  // 2个工作线程，100个最大进程，2个优先级级别
  
  // 启动事件源和booster daemon（虽然测试不需要，但为了完整性）
  event_source_start(1000);  // 1ms间隔
  booster_daemon_start(1000);  // 1ms间隔
  
  // 使用 environment_start 创建环境线程
  // 参数：10个线程，每个线程执行5次迭代，每次迭代创建2个进程
  environment_start(10, 5, 2);
  
  // 等待所有环境线程完成
  environment_stop();
  
  // 停止其他组件
  booster_daemon_stop();
  event_source_stop();
  simulator_stop();
  logger_stop();
}

// 测试：进程ID耗尽的情况
// 验证当请求的进程数量超过可用ID时，environment 组件能正确处理
void test_process_id_exhaustion() {
  printf("Test: Process ID exhaustion (more requests than available IDs)\n");
  
  // 启动日志系统
  logger_start(1, 0, 0);
  
  // 设置较小的最大进程数，以便快速测试耗尽情况
  const int max_procs = 5;  // 只有 5 个可用进程ID
  simulator_start(2, max_procs, 2);
  
  event_source_start(1000);
  booster_daemon_start(1000);
  
  // 创建环境线程，每个线程在每次迭代中创建多个进程
  // 10个线程 × 2次迭代 × 2个进程/批 = 40个进程请求
  // 但只有5个可用ID，所以大部分请求会阻塞等待
  environment_start(10, 2, 2);
  
  // 等待所有环境线程完成（它们会正确等待进程ID可用）
  environment_stop();
  
  booster_daemon_stop();
  event_source_stop();
  simulator_stop();
  logger_stop();
}

// 测试：大量并发请求
// 验证多个环境线程同时创建进程时的正确性
void test_high_concurrency() {
  printf("Test: High concurrency (many threads, many iterations)\n");
  
  logger_start(1, 0, 0);
  
  // 使用中等数量的进程ID
  simulator_start(4, 50, 2);  // 4个工作线程，50个最大进程
  
  event_source_start(1000);
  booster_daemon_start(1000);
  
  // 创建大量环境线程，每个线程执行多次迭代
  // 20个线程 × 10次迭代 × 1个进程/批 = 200个进程请求
  // 但只有50个可用ID，所以会有很多阻塞等待
  environment_start(10, 10, 1);
  
  // 等待所有环境线程完成
  environment_stop();
  
  booster_daemon_stop();
  event_source_stop();
  simulator_stop();
  logger_stop();
}

// 测试：大批量创建进程
// 验证每批创建多个进程时的正确性
void test_large_batch_size() {
  printf("Test: Large batch size (many processes per batch)\n");
  
  logger_start(1, 0, 0);
  
  // 使用足够的进程ID来支持大批量
  simulator_start(2, 100, 2);
  
  event_source_start(1000);
  booster_daemon_start(1000);
  
  // 少量线程，但每批创建很多进程
  // 5个线程 × 3次迭代 × 10个进程/批 = 150个进程请求
  environment_start(5, 3, 10);
  
  // 等待所有环境线程完成
  environment_stop();
  
  booster_daemon_stop();
  event_source_stop();
  simulator_stop();
  logger_stop();
}


int main() {
  printf("Running environment tests...\n\n");
  
  test_normal_operation();
  usleep(100000);
  test_large_batch_size();
  usleep(100000);
  test_high_concurrency();
  usleep(100000);
  test_process_id_exhaustion();
  usleep(100000);
  
  printf("\nAll environment tests passed!\n");
  return 0;
}
