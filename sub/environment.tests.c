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

// test normal operation with sufficient process IDs
void test_normal_operation() {
  printf("Test: Normal operation (sufficient process IDs)\n");
  
  logger_start(1, 1, 0);
  simulator_start(2, 100, 2);
  event_source_start(1000);
  booster_daemon_start(1000);
  environment_start(10, 5, 2);
  environment_stop();
  booster_daemon_stop();
  event_source_stop();
  simulator_stop();
  logger_stop();
}

// test high concurrency - many threads creating processes
void test_high_concurrency() {
  printf("Test: High concurrency (many threads, many iterations)\n");
  
  logger_start(1, 1, 0);
  simulator_start(4, 50, 2);
  event_source_start(1000);
  booster_daemon_start(1000);
  environment_start(10, 10, 1);
  environment_stop();
  booster_daemon_stop();
  event_source_stop();
  simulator_stop();
  logger_stop();
}

// test large batch size
void test_large_batch_size() {
  printf("Test: Large batch size (many processes per batch)\n");
  
  logger_start(1, 1, 0);
  simulator_start(2, 100, 2);
  event_source_start(1000);
  booster_daemon_start(1000);
  environment_start(5, 3, 10);
  environment_stop();
  booster_daemon_stop();
  event_source_stop();
  simulator_stop();
  logger_stop();
}

// test process ID exhaustion
void test_process_id_exhaustion() {
  printf("Test: Process ID exhaustion (more requests than available IDs)\n");
  
  logger_start(1, 1, 0);
  const int max_procs = 5;
  simulator_start(2, max_procs, 2);
  event_source_start(1000);
  booster_daemon_start(1000);
  environment_start(10, 2, 2);
  environment_stop();
  booster_daemon_stop();
  event_source_stop();
  simulator_stop();
  logger_stop();
}

int main() {
  printf("Running environment tests...\n\n");
  
  test_normal_operation();
  test_high_concurrency();
  test_large_batch_size();
  test_process_id_exhaustion();
  
  printf("\nAll environment tests passed!\n");
  return 0;
}
