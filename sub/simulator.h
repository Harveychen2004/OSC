#ifndef _SIMULATOR_H_
#define _SIMULATOR_H_

#include "evaluator.h"
#include "priority_queue.h"
#include "non_blocking_queue.h"
#include <pthread.h>
#include <semaphore.h>

typedef unsigned int ProcessIdT;

typedef enum ProcessState {
  unallocated,
  ready,
  running,
  blocked,
  terminated
} ProcessStateT;

typedef struct Process {
  ProcessIdT id;
  ProcessStateT state;
  PriorityT priority;
  PriorityT initial_priority;
  EvaluatorCodeT code;
  unsigned int PC;
  unsigned int cpu_time;
  ReasonT reason;
  sem_t wait_sem;
  pthread_mutex_t wait_mutex;
  int waiters_count;
} ProcessT;

static PriorityQueueT ready_queue;
static NonBlockingPriorityQueueT blocked_queue;
static ProcessT* processes;

static int* thread_ids;
static pthread_t* worker_threads;
static int max_processes; 
static int num_worker_threads;
static PriorityT max_priority_level;

static sem_t available_process_slots;
static pthread_mutex_t process_alloc_mutex;
static NonBlockingQueueT free_process_ids;

void simulator_start(int threads, int max_processes, PriorityT max_priority_level);
void simulator_stop();
ProcessIdT simulator_create_process_with_priority(EvaluatorCodeT const code, PriorityT priority);
ProcessIdT simulator_create_process(EvaluatorCodeT const code);
void simulator_wait(ProcessIdT pid);
void simulator_event();
void simulator_event_terminate();
void simulator_boost_priority();
void* simulator_routine(void* arg);
void simulator_release_process_slot(ProcessIdT pid);

#endif
