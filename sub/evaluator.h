#ifndef _EVALUATOR_H_
#define _EVALUATOR_H_

#define TIME_SLICE_LENGTH 100

typedef enum Reason {
  reason_terminated,
  reason_timeslice_ended,
  reason_blocked,
} ReasonT;

typedef struct EvaluatorResult {
  unsigned int PC;
  unsigned int cpu_time;
  ReasonT reason;
} EvaluatorResultT;

typedef struct EvaluatorCode {
  EvaluatorResultT (*implementation)(unsigned int, unsigned int);
  unsigned int parameter;
} EvaluatorCodeT;

EvaluatorResultT evaluator_evaluate(EvaluatorCodeT const code, unsigned int PC);
EvaluatorCodeT evaluator_terminates_after(unsigned int steps);
extern EvaluatorCodeT const evaluator_infinite_loop;
EvaluatorCodeT evaluator_blocking_terminates_after(unsigned int steps);

#endif
