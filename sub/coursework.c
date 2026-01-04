#include "simulator.h"
#include "environment.h"
#include "event_source.h"
#include "booster_daemon.h"
#include "logger.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 模拟器工作线程数量（默认值）
#ifndef SIMULATOR_THREADS
#define SIMULATOR_THREADS 2
#endif

// 模拟器最大进程数量（默认值）
#ifndef SIMULATOR_MAX_PROCESSES
#define SIMULATOR_MAX_PROCESSES 512
#endif

// 模拟器最大优先级级别（默认值）
#ifndef SIMULATOR_MAX_PRIORITY_LEVEL
#define SIMULATOR_MAX_PRIORITY_LEVEL 2
#endif

// 环境线程数量（默认值）
#ifndef ENVIRONMENT_THREADS
#define ENVIRONMENT_THREADS 20
#endif

// 每个环境线程的迭代次数（默认值）
#ifndef ITERATIONS
#define ITERATIONS 100
#endif

// 每批创建的进程数量（默认值）
#ifndef BATCH_SIZE
#define BATCH_SIZE 1
#endif

// 事件源间隔时间（微秒，默认值）
#ifndef EVENT_SOURCE_INTERVAL
#define EVENT_SOURCE_INTERVAL 10
#endif

// 优先级提升守护进程间隔时间（微秒，默认值）
#ifndef BOOSTER_DAEMON_INTERVAL
#define BOOSTER_DAEMON_INTERVAL 10
#endif

// 主函数：操作系统模拟器的主程序
// 参数: argc - 命令行参数数量
//      argv - 命令行参数数组
//            argv[1]: logger_stream ("true" 或 "false")
//            argv[2]: debug_stream ("true" 或 "false")
//            argv[3]: priority_stream ("true" 或 "false")
int main(int argc, char* argv[]) {
  // 检查命令行参数数量
  if(argc < 4) {
    printf("Usage: %s <logger_stream> <debug_stream> <priority_stream>\n", argv[0]);
    exit(-1);
  }
  
  // 解析命令行参数：将 "false" 字符串转换为 0，其他转换为非零值
  int const logger_stream = strcmp(argv[1], "false");
  int const debug_stream = strcmp(argv[2], "false");
  int const priority_stream = strcmp(argv[3], "false");
  
  // 启动日志系统
  logger_start(logger_stream, debug_stream, priority_stream);
  logger_write("Starting simulator");
  // debug_write("Starting simulator");
  // priority_write("Starting simulator");
  
  // 启动模拟器
  simulator_start(SIMULATOR_THREADS, SIMULATOR_MAX_PROCESSES, SIMULATOR_MAX_PRIORITY_LEVEL);

  // ProcessIdT pid = simulator_create_process(evaluator_terminates_after(5));
  // simulator_wait(pid);
  
  // 启动事件源（定期发送 I/O 事件）
  event_source_start(EVENT_SOURCE_INTERVAL);
  
  // 启动优先级提升守护进程（定期提升低优先级进程）
  booster_daemon_start(BOOSTER_DAEMON_INTERVAL);
  
  // 启动环境组件（创建进程并等待它们完成）
  environment_start(ENVIRONMENT_THREADS, ITERATIONS, BATCH_SIZE);
  
  // 按相反顺序停止所有组件
  environment_stop();
  booster_daemon_stop();
  simulator_stop();
  event_source_stop();
  
  // 停止日志系统
  logger_write("Stopping simulator");
  logger_stop(); 

  return 0;
}
