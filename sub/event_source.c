#include "event_source.h"
#include "utilities.h"
#include "simulator.h"

#include <pthread.h>
#include <time.h>
#include <assert.h>

pthread_t event_source_thread;
int event_source_thread_created = 0;
int event_source_terminated = 0;
pthread_mutex_t event_source_mutex = PTHREAD_MUTEX_INITIALIZER;
useconds_t event_source_interval = 0;

void* event_source_routine(void* arg) {
    useconds_t interval = event_source_interval;
    assert(interval > 0);
    while (1) {
        debug_mutex_lock(&event_source_mutex, "event_source_mutex (routine, check)");
        int terminated = event_source_terminated;
        debug_mutex_unlock(&event_source_mutex, "event_source_mutex (routine, check)");
        
        if (terminated) {
            break;
        }
        
        simulator_event();
        usleep(interval);
    }
    return NULL;
}

// start event source - create thread that periodically calls simulator_event
void event_source_start(useconds_t interval) {
    assert(interval > 0);
    
    debug_mutex_lock(&event_source_mutex, "event_source_mutex (start, init)");
    event_source_interval = interval;
    event_source_terminated = 0;
    debug_mutex_unlock(&event_source_mutex, "event_source_mutex (start, init)");
    
    int ret = pthread_create(&event_source_thread, NULL, event_source_routine, NULL);
    assert(ret == 0);
    
    debug_mutex_lock(&event_source_mutex, "event_source_mutex (start, mark_created)");
    event_source_thread_created = 1;
    debug_mutex_unlock(&event_source_mutex, "event_source_mutex (start, mark_created)");
}

void event_source_stop() {
    debug_mutex_lock(&event_source_mutex, "event_source_mutex (stop, check)");
    if (event_source_thread_created) {
        event_source_terminated = 1;
        debug_mutex_unlock(&event_source_mutex, "event_source_mutex (stop, before_join)");
        
        pthread_join(event_source_thread, NULL);
        
        debug_mutex_lock(&event_source_mutex, "event_source_mutex (stop, reset)");
        event_source_thread_created = 0;
        event_source_terminated = 0;
    }
    debug_mutex_unlock(&event_source_mutex, "event_source_mutex (stop, final)");
}

