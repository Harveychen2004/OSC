#ifndef _EVENT_SOURCE_H_
#define _EVENT_SOURCE_H_

#include <unistd.h>
#include <pthread.h>

static pthread_t event_source_thread;
static int event_source_thread_created = 0;
static int event_source_terminated = 0;
static pthread_mutex_t event_source_mutex = PTHREAD_MUTEX_INITIALIZER;
static useconds_t event_source_interval = 0;

void* event_source_routine(void* arg);
void event_source_start(useconds_t interval);
void event_source_stop();

#endif
