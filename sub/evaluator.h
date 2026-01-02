#ifndef _EVALUATOR_H_
#define _EVALUATOR_H_

// 时间片长度常量：表示一个标准时间片的抽象时间单位
#define TIME_SLICE_LENGTH 100

// 进程执行停止的原因枚举
// 用于表示 evaluator 执行代码后停止的原因
typedef enum Reason {
  reason_terminated,      // 进程已终止
  reason_timeslice_ended,  // 时间片结束，需要重新调度
  reason_blocked,          // 进程阻塞，等待 I/O 事件
} ReasonT;

// 评估结果结构体
// 包含 evaluator 执行代码后返回的所有信息
typedef struct EvaluatorResult {
  unsigned int PC;        // 新的程序计数器值，用于下次继续执行
  unsigned int cpu_time;  // 本次执行使用的 CPU 时间（抽象单位）
  ReasonT reason;         // 停止执行的原因
} EvaluatorResultT;

// 可执行代码结构体
// 封装了要执行的代码和其参数，使用函数指针实现策略模式
typedef struct EvaluatorCode {
  // 函数指针：指向具体的执行实现函数
  // 参数1: PC (程序计数器)
  // 参数2: parameter (从结构体中传递的参数)
  EvaluatorResultT (*implementation)(unsigned int, unsigned int);
  unsigned int parameter;  // 传递给 implementation 函数的参数
} EvaluatorCodeT;


// 核心函数：模拟在 CPU 上执行代码
// 参数: code - 要执行的代码结构体
//      PC   - 程序计数器，首次执行应为 0
// 返回: EvaluatorResultT - 执行结果，包含新的 PC、CPU 时间和停止原因
EvaluatorResultT evaluator_evaluate(EvaluatorCodeT const code, unsigned int PC);

// 创建一个会在指定步数后终止的 CPU 绑定进程
// 参数: steps - 进程执行的总步数
// 返回: EvaluatorCodeT - 可执行的代码结构体
EvaluatorCodeT evaluator_terminates_after(unsigned int steps);

// 无限循环进程（永远不会终止）
// 每次执行都使用完整时间片，然后返回 reason_timeslice_ended
extern EvaluatorCodeT const evaluator_infinite_loop;

// 创建一个可能阻塞的进程，在指定步数后终止
// 参数: steps - 进程执行的总步数
// 返回: EvaluatorCodeT - 可执行的代码结构体
// 行为: 偶数步会阻塞，奇数步是 CPU 绑定，最后一步终止
EvaluatorCodeT evaluator_blocking_terminates_after(unsigned int steps);

#endif
