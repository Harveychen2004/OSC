#ifndef _EVENT_SOURCE_H_
#define _EVENT_SOURCE_H_

#include <unistd.h>
#include <pthread.h>

extern pthread_t event_source_thread;
extern int event_source_thread_created;
extern int event_source_terminated;
extern pthread_mutex_t event_source_mutex;
extern useconds_t event_source_interval;

void* event_source_routine(void* arg);
void event_source_start(useconds_t interval);
void event_source_stop();

#endif
