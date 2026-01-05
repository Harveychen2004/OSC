#include "simulator.h"
#include "list.h"
#include "non_blocking_queue.h"
#include "blocking_queue.h"
#include "utilities.h"
#include "logger.h"

#include <pthread.h>
#include <semaphore.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

PriorityQueueT ready_queue;
NonBlockingPriorityQueueT blocked_queue;
ProcessT* processes;

int* thread_ids;
pthread_t* worker_threads;
int max_processes; 
int num_worker_threads;
PriorityT max_priority_level;

sem_t available_process_slots;
pthread_mutex_t process_alloc_mutex;
NonBlockingQueueT free_process_ids;

// worker thread routine - get process from ready queue and execute
void* simulator_routine(void* arg) {
  int thread_id = *(int*)arg;
  
  char message[256];
  snprintf(message, sizeof(message), "Worker thread %d started", thread_id);
  logger_write(message);
  
  while (1) {
    ProcessIdT pid;
    int pop_result = priority_queue_pop(&ready_queue, &pid);
    
    if (pop_result != 0) {
      break;
    }
    
    int index = (int)(pid - 1);
    assert(index >= 0 && index < max_processes);
    
    ProcessT* process = &processes[index];
    assert(process->id == pid);
    
    process->state = running;
    
    EvaluatorResultT result = evaluator_evaluate(process->code, process->PC);
    process->PC = result.PC;
    process->cpu_time = result.cpu_time;
    process->reason = result.reason;
    
    switch (result.reason) {
      case reason_timeslice_ended:
        process->priority = process->initial_priority;  // restore original priority
        process->state = ready;
        priority_queue_push(&ready_queue, process->priority, pid);
        break;
        
      case reason_blocked:
        process->state = blocked;
        non_blocking_priority_queue_push(&blocked_queue, process->priority, pid);
        {
          char message[256];
          snprintf(message, sizeof(message), "Process %d blocked (PC=%u)", pid, process->PC);
          logger_write(message);
        }
        break;
        
      case reason_terminated:
        // need lock before setting state to avoid race condition
        debug_mutex_lock(&process->wait_mutex, "process[%d]->wait_mutex (terminated)", pid);
        process->state = terminated;
        
        int waiters = process->waiters_count;
        for (int i = 0; i < waiters; i++) {
          debug_sem_post(&process->wait_sem, "process[%d]->wait_sem (terminated, %d/%d)", pid, i+1, waiters);
        }
        process->waiters_count = 0;
        debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (terminated)", pid);
        
        char message[256];
        snprintf(message, sizeof(message), "Process %d terminated", pid);
        logger_write(message);
        simulator_release_process_slot(pid);
        break;
        
      default:
        assert(0);
        break;
    }
  }
  return NULL;
}

// start simulator - create worker threads and init data structures
void simulator_start(int thread_count, int max_procs, PriorityT max_pri_level) {
  assert(thread_count > 0);
  assert(max_procs > 0);
  assert(max_pri_level > 0);
  
  num_worker_threads = thread_count;
  max_processes = max_procs;
  max_priority_level = max_pri_level;
  
  processes = (ProcessT*)checked_malloc(sizeof(ProcessT) * max_processes);
  for (int i = 0; i < max_processes; i++) {
    processes[i].id = (ProcessIdT)(i + 1);
    processes[i].state = unallocated;
    processes[i].code = evaluator_terminates_after(3);
    processes[i].PC = 0;
    processes[i].cpu_time = 0;
    processes[i].reason = reason_terminated;
    sem_init(&processes[i].wait_sem, 0, 0);
    pthread_mutex_init(&processes[i].wait_mutex, NULL);
    processes[i].waiters_count = 0;
  }

  non_blocking_queue_create(&free_process_ids);
  for (int i = 0; i < max_processes; i++) {
    ProcessIdT pid = (ProcessIdT)(i + 1);
    non_blocking_queue_push(&free_process_ids, pid);
  }

  sem_init(&available_process_slots, 0, max_processes);
  pthread_mutex_init(&process_alloc_mutex, NULL);

  priority_queue_create(&ready_queue, max_priority_level + 1);
  non_blocking_priority_queue_create(&blocked_queue, max_priority_level + 1);

  worker_threads = (pthread_t*)checked_malloc(sizeof(pthread_t) * thread_count);
  thread_ids = (int*)checked_malloc(sizeof(int) * thread_count);
  
  for (int i = 0; i < thread_count; i++) {
    thread_ids[i] = i;
    int ret = pthread_create(&worker_threads[i], NULL, simulator_routine, &thread_ids[i]);
    if (ret != 0) {
      char thread_name[64];
      snprintf(thread_name, sizeof(thread_name), "worker thread %d", i);
      log_pthread_create_error(ret, thread_name);
      // cleanup already created threads
      priority_queue_terminate(&ready_queue);
      for (int j = 0; j < i; j++) {
        pthread_join(worker_threads[j], NULL);
      }
      checked_free(worker_threads);
      checked_free(thread_ids);
      worker_threads = NULL;
      thread_ids = NULL;
      abort();
    }
  }
}

// stop simulator and cleanup
void simulator_stop() {
  priority_queue_terminate(&ready_queue);
  
  for (int i = 0; i < num_worker_threads; i++) {
    pthread_join(worker_threads[i], NULL);
  }
  
  simulator_event_terminate();
  
  if (processes != NULL) {
    for (int i = 0; i < max_processes; i++) {
      ProcessT* process = &processes[i];
      
      if (process->state != unallocated && process->state != terminated) {
        debug_mutex_lock(&process->wait_mutex, "process[%d]->wait_mutex (stop, terminate)", process->id);
        process->state = terminated;
        
        int waiters = process->waiters_count;
        for (int j = 0; j < waiters; j++) {
          debug_sem_post(&process->wait_sem, "process[%d]->wait_sem (stop, terminate, %d/%d)", process->id, j+1, waiters);
        }
        process->waiters_count = 0;
        debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (stop, terminate)", process->id);
        
        simulator_release_process_slot(process->id);
      }
    }
  }
  
  if (thread_ids != NULL) {
    checked_free(thread_ids);
    thread_ids = NULL;
  }
  
  if (worker_threads != NULL) {
    checked_free(worker_threads);
    worker_threads = NULL;
  }

  if (processes != NULL) {
    for (int i = 0; i < max_processes; i++) {
      sem_destroy(&processes[i].wait_sem);
      pthread_mutex_destroy(&processes[i].wait_mutex);
    }
    checked_free(processes);
    processes = NULL;
  }

  non_blocking_queue_destroy(&free_process_ids);
  sem_destroy(&available_process_slots);
  pthread_mutex_destroy(&process_alloc_mutex);
  priority_queue_destroy(&ready_queue);
  non_blocking_priority_queue_destroy(&blocked_queue);
}

// create new process with priority
ProcessIdT simulator_create_process_with_priority(EvaluatorCodeT const code, PriorityT priority) {
  assert(priority <= max_priority_level);
  
  debug_sem_wait(&available_process_slots, "available_process_slots (create_process, priority=%u)", priority);
  debug_mutex_lock(&process_alloc_mutex, "process_alloc_mutex (create_process, priority=%u)", priority);

  unsigned int pid_value;
  int pop_result = non_blocking_queue_pop(&free_process_ids, &pid_value);
  
  assert(pop_result == 0);
  ProcessIdT pid = (ProcessIdT)pid_value;
  assert(pid > 0 && pid <= (ProcessIdT)max_processes);

  int index = (int)(pid - 1);
  assert(processes[index].state == unallocated);
  
  processes[index].id = pid;
  processes[index].state = ready;
  processes[index].code = code;
  processes[index].priority = priority;
  processes[index].initial_priority = priority;
  processes[index].PC = 0;
  processes[index].cpu_time = 0;
  processes[index].reason = reason_timeslice_ended;
  processes[index].waiters_count = 0;

  debug_mutex_unlock(&process_alloc_mutex, "process_alloc_mutex (create_process, pid=%u)", pid);
  priority_queue_push(&ready_queue, priority, pid);

  char message[256];
  snprintf(message, sizeof(message), "Process %d created", pid);
  logger_write(message);

  return pid;
}

// create process with random priority
ProcessIdT simulator_create_process(EvaluatorCodeT const code) {
  PriorityT random_priority = (PriorityT)(rand() % (max_priority_level + 1));
  return simulator_create_process_with_priority(code, random_priority);
}

// release process slot when process terminated
void simulator_release_process_slot(ProcessIdT pid) {
  assert(pid > 0 && pid <= (ProcessIdT)max_processes);
  int index = (int)(pid - 1);

  debug_mutex_lock(&process_alloc_mutex, "process_alloc_mutex (release_slot, pid=%u)", pid);
  assert(processes[index].id == pid);
  assert(processes[index].state == terminated);

  debug_mutex_lock(&processes[index].wait_mutex, "process[%d]->wait_mutex (release_slot)", pid);
  processes[index].waiters_count = 0;
  debug_mutex_unlock(&processes[index].wait_mutex, "process[%d]->wait_mutex (release_slot)", pid);

  processes[index].state = unallocated;
  debug_mutex_unlock(&process_alloc_mutex, "process_alloc_mutex (release_slot, pid=%u)", pid);
    
  non_blocking_queue_push(&free_process_ids, pid);
  debug_sem_post(&available_process_slots, "available_process_slots (release_slot, pid=%u)", pid);
}

// wait for process to terminate
void simulator_wait(ProcessIdT pid) {
  assert(pid > 0 && pid <= (ProcessIdT)max_processes);
  int index = (int)(pid - 1);
  
  char message[256];
  snprintf(message, sizeof(message), "Waiting for process %d to terminate", pid);
  logger_write(message);
  
  ProcessT* process = &processes[index];
  
  debug_mutex_lock(&process->wait_mutex, "process[%d]->wait_mutex (wait)", pid);
  
  if (process->id != pid) {
    debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (wait, id_mismatch)", pid);
    return;
  }
  
  if (process->state == terminated) {
    debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (wait, already_terminated)", pid);
    return;
  }
  
  if (process->state == unallocated) {
    debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (wait, unallocated)", pid);
    return;
  }
  
  process->waiters_count++;
  
  if (process->state == terminated) {
    debug_sem_post(&process->wait_sem, "process[%d]->wait_sem (wait, self_wake)", pid);
    process->waiters_count--;
    debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (wait, self_wake)", pid);
    return;
  }
  
  debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (wait, before_sem_wait)", pid);
  debug_sem_wait(&process->wait_sem, "process[%d]->wait_sem (wait)", pid);
}

// handle IO event - move process from blocked to ready queue
void simulator_event() {
  ProcessIdT pid;
  
  if (non_blocking_priority_queue_empty(&blocked_queue)) {
    return;
  }
  
  int pop_result = non_blocking_priority_queue_pop(&blocked_queue, &pid);
  
  if (pop_result != 0) {
    return;
  }
  
  int index = (int)(pid - 1);
  assert(index >= 0 && index < max_processes);
  
  ProcessT* process = &processes[index];
  assert(process->id == pid);
  assert(process->state == blocked);
  
  process->state = ready;
  priority_queue_push(&ready_queue, process->priority, pid);

  char message[256];
  snprintf(message, sizeof(message), "Process %d blocked to ready", pid);
  logger_write(message);
}

// terminate all blocked processes
void simulator_event_terminate() {
  while (1) {
    ProcessIdT pid;
    int pop_result = non_blocking_priority_queue_pop(&blocked_queue, &pid);
    
    if (pop_result != 0) {
      break;
    }
    
    int index = (int)(pid - 1);
    assert(index >= 0 && index < max_processes);
    
    ProcessT* process = &processes[index];
    
    if (process->id != pid || process->state != blocked) {
      continue;
    }
    
    debug_mutex_lock(&process->wait_mutex, "process[%d]->wait_mutex (event_terminate)", pid);
    process->state = terminated;
    
    int waiters = process->waiters_count;
    for (int i = 0; i < waiters; i++) {
      debug_sem_post(&process->wait_sem, "process[%d]->wait_sem (event_terminate, %d/%d)", pid, i+1, waiters);
    }
    process->waiters_count = 0;
    
    debug_mutex_unlock(&process->wait_mutex, "process[%d]->wait_mutex (event_terminate)", pid);
    
    char message[256];
    snprintf(message, sizeof(message), "Process %d terminated (event_terminate)", pid);
    logger_write(message);
    simulator_release_process_slot(pid);
  }
}

// boost priority of low priority process - called by booster daemon
void simulator_boost_priority() {
  ProcessT* candidate = NULL;
  PriorityT highest_priority_value = 0;  // find process with highest priority value (lowest priority)
  
  for (int i = 0; i < max_processes; i++) {
    ProcessT* process = &processes[i];
    
    if (process->state == ready && 
        process->priority > highest_priority_value && 
        process->priority > 0) {
      candidate = process;
      highest_priority_value = process->priority;
    }
  }
  
  if (candidate != NULL) {
    PriorityT old_priority = candidate->priority;
    candidate->priority = old_priority - 1;  // boost: decrease priority value (lower value = higher priority)
    
    char message[256];
    snprintf(message, sizeof(message), "Process %d priority boosted from %u to %u", 
             candidate->id, old_priority, candidate->priority);
    priority_write(message);
  }
}
