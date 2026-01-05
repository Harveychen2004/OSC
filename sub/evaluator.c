#include "evaluator.h"
#include "simulator.h"

#include <assert.h>
#include <unistd.h>

#define SMALL_DURATION (unsigned int)(TIME_SLICE_LENGTH / 10)
#define MEDIUM_DURATION (unsigned int)(TIME_SLICE_LENGTH / 2)

#ifndef SLEEP_PER_CPU_CYCLE
#define SLEEP_PER_CPU_CYCLE 5
#endif

// evaluate code on CPU - sleep to simulate execution time
EvaluatorResultT evaluator_evaluate(EvaluatorCodeT const code, unsigned int PC) {
  EvaluatorResultT const result = code.implementation(PC, code.parameter);
  
  assert(result.reason == reason_terminated ||
	 result.reason == reason_timeslice_ended ||
	 result.reason == reason_blocked);
  assert(result.cpu_time);
  
  usleep(SLEEP_PER_CPU_CYCLE * result.cpu_time);
  return result;
}

// CPU bound process - runs until steps reached then terminate
EvaluatorResultT implementation_cpu_bound(unsigned int PC, unsigned int steps) {
  assert(steps);
  EvaluatorResultT result;
  
  result.PC = PC + 1;
  
  if(result.PC == steps) {
    result.reason = reason_terminated;
    result.cpu_time = SMALL_DURATION;
  } else {
    result.reason = reason_timeslice_ended;
    result.cpu_time = TIME_SLICE_LENGTH;
  }
  return result;
}

EvaluatorCodeT evaluator_terminates_after(unsigned int steps) {
  EvaluatorCodeT const code = { implementation_cpu_bound, steps };
  return code;
}

// infinite loop process - never terminates
EvaluatorResultT implementation_infinite_loop(unsigned int PC, unsigned int unused) {
  assert(PC < 2);
  EvaluatorResultT result;
  
  result.cpu_time = TIME_SLICE_LENGTH;
  result.reason = reason_timeslice_ended;
  result.PC = (PC + 1) % 2;
  return result;
}

EvaluatorCodeT const evaluator_infinite_loop = { implementation_infinite_loop, 0}; 

// blocking process - blocks on even steps, CPU bound on odd, terminates at end
EvaluatorResultT implementation_blocking(unsigned int PC, unsigned int PC_max) {
  assert(PC_max);
  assert(PC < PC_max);
  EvaluatorResultT result;
  
  result.PC = PC + 1;
  
  if(result.PC == PC_max) {
    result.reason = reason_terminated;
    result.cpu_time = SMALL_DURATION;
  } 
  else if(result.PC % 2) {
    result.reason = reason_blocked;
    result.cpu_time = MEDIUM_DURATION;
  } 
  else {
    result.reason = reason_timeslice_ended;
    result.cpu_time = TIME_SLICE_LENGTH;
  }
  return result;
}

EvaluatorCodeT evaluator_blocking_terminates_after(unsigned int steps) {
  EvaluatorCodeT code = { implementation_blocking, steps };
  return code;
}
