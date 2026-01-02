#include "evaluator.h"
#include "simulator.h"

#include <assert.h>
#include <unistd.h>

// 短持续时间：用于进程终止时的 CPU 时间（时间片的 1/10）
#define SMALL_DURATION (unsigned int)(TIME_SLICE_LENGTH / 10)
// 中等持续时间：用于阻塞进程的 CPU 时间（时间片的 1/2）
#define MEDIUM_DURATION (unsigned int)(TIME_SLICE_LENGTH / 2)

// 每个 CPU 周期对应的实际睡眠时间（微秒）
// 实际睡眠时间 = SLEEP_PER_CPU_CYCLE * cpu_time（微秒）
#ifndef SLEEP_PER_CPU_CYCLE
#define SLEEP_PER_CPU_CYCLE 5
#endif

// 核心评估函数：模拟在 CPU 上执行代码
// 这个函数会调用代码的实现函数，然后根据返回的 cpu_time 进行实际睡眠
// 以模拟真实的 CPU 执行时间
EvaluatorResultT evaluator_evaluate(EvaluatorCodeT const code, unsigned int PC) {
  // 调用具体的实现函数，传入当前 PC 和参数
  EvaluatorResultT const result = code.implementation(PC, code.parameter);
  
  // 断言：确保返回的原因必须是三种之一
  assert(result.reason == reason_terminated ||
	 result.reason == reason_timeslice_ended ||
	 result.reason == reason_blocked);
  // 断言：确保 CPU 时间不为 0
  assert(result.cpu_time);
  
  // 根据 CPU 时间进行实际睡眠，模拟 CPU 执行时间
  // 睡眠时间与 cpu_time 成正比
  usleep(SLEEP_PER_CPU_CYCLE * result.cpu_time);
  return result;
}

// CPU 绑定进程的实现函数
// 这种进程会持续执行直到达到指定步数，然后终止
// 参数: PC - 当前程序计数器
//      steps - 总步数（从 parameter 传入）
EvaluatorResultT implementation_cpu_bound(unsigned int PC, unsigned int steps) {
  assert(steps);
  EvaluatorResultT result;
  
  // 程序计数器递增
  result.PC = PC + 1;
  
  // 如果达到总步数，进程终止
  if(result.PC == steps) {
    result.reason = reason_terminated;
    result.cpu_time = SMALL_DURATION;  // 终止时使用短时间
  } else {
    // 否则时间片结束，需要重新调度
    result.reason = reason_timeslice_ended;
    result.cpu_time = TIME_SLICE_LENGTH;  // 使用完整时间片
  }
  return result;
}

// 创建会终止的 CPU 绑定进程
// 将 implementation_cpu_bound 函数和步数封装成 EvaluatorCodeT
EvaluatorCodeT evaluator_terminates_after(unsigned int steps) {
  EvaluatorCodeT const code = { implementation_cpu_bound, steps };
  return code;
}

// 无限循环进程的实现函数
// 这种进程永远不会终止，每次执行都使用完整时间片
// 参数: PC - 当前程序计数器（在 0 和 1 之间循环）
//      unused - 未使用的参数
EvaluatorResultT implementation_infinite_loop(unsigned int PC, unsigned int unused) {
  assert(PC < 2);
  EvaluatorResultT result;
  
  // 使用完整时间片
  result.cpu_time = TIME_SLICE_LENGTH;
  // 总是返回时间片结束，需要重新调度
  result.reason = reason_timeslice_ended;
  // PC 在 0 和 1 之间循环
  result.PC = (PC + 1) % 2;
  return result;
}

// 无限循环进程的全局常量
// 使用 implementation_infinite_loop 作为实现，参数为 0（未使用）
EvaluatorCodeT const evaluator_infinite_loop = { implementation_infinite_loop, 0}; 

// 可能阻塞的进程的实现函数
// 这种进程在偶数步会阻塞，奇数步是 CPU 绑定，最后一步终止
// 参数: PC - 当前程序计数器
//      PC_max - 最大程序计数器值（总步数，从 parameter 传入）
EvaluatorResultT implementation_blocking(unsigned int PC, unsigned int PC_max) {
  assert(PC_max);
  assert(PC < PC_max);  // PC 必须小于最大值
  EvaluatorResultT result;
  
  // 程序计数器递增
  result.PC = PC + 1;
  
  // 如果达到最大步数，进程终止
  if(result.PC == PC_max) {
    result.reason = reason_terminated;
    result.cpu_time = SMALL_DURATION;
  } 
  // 偶数步（PC % 2 == 1，因为 PC 已经递增）会阻塞
  else if(result.PC % 2) {
    result.reason = reason_blocked;
    result.cpu_time = MEDIUM_DURATION;  // 阻塞时使用中等时间
  } 
  // 奇数步是 CPU 绑定
  else {
    result.reason = reason_timeslice_ended;
    result.cpu_time = TIME_SLICE_LENGTH;  // 使用完整时间片
  }
  return result;
}

// 创建可能阻塞的进程
// 将 implementation_blocking 函数和步数封装成 EvaluatorCodeT
EvaluatorCodeT evaluator_blocking_terminates_after(unsigned int steps) {
  EvaluatorCodeT code = { implementation_blocking, steps };
  return code;
}
