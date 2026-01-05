#include "booster_daemon.h"
#include "utilities.h"
#include "simulator.h"

#include <pthread.h>
#include <assert.h>

pthread_t booster_daemon_thread;
int booster_daemon_thread_created = 0;
int booster_daemon_terminated = 0;
pthread_mutex_t booster_daemon_mutex = PTHREAD_MUTEX_INITIALIZER;
useconds_t booster_daemon_interval = 0;

void* booster_daemon_routine(void* arg) {
    useconds_t interval = booster_daemon_interval;
    assert(interval > 0);
    while (1) {
        debug_mutex_lock(&booster_daemon_mutex, "booster_daemon_mutex (routine, check)");
        int terminated = booster_daemon_terminated;
        debug_mutex_unlock(&booster_daemon_mutex, "booster_daemon_mutex (routine, check)");
        
        if (terminated) {
            break;
        }
        
        simulator_boost_priority();
        usleep(interval);
    }
    return NULL;
}

// start booster daemon thread - boost low priority process periodically
void booster_daemon_start(useconds_t interval) {
    assert(interval > 0);
    
    debug_mutex_lock(&booster_daemon_mutex, "booster_daemon_mutex (start, init)");
    booster_daemon_interval = interval;
    booster_daemon_terminated = 0;
    debug_mutex_unlock(&booster_daemon_mutex, "booster_daemon_mutex (start, init)");
    
    int ret = pthread_create(&booster_daemon_thread, NULL, booster_daemon_routine, NULL);
    assert(ret == 0);
    
    debug_mutex_lock(&booster_daemon_mutex, "booster_daemon_mutex (start, mark_created)");
    booster_daemon_thread_created = 1;
    debug_mutex_unlock(&booster_daemon_mutex, "booster_daemon_mutex (start, mark_created)");
}

void booster_daemon_stop() {
    debug_mutex_lock(&booster_daemon_mutex, "booster_daemon_mutex (stop, check)");
    if (booster_daemon_thread_created) {
        booster_daemon_terminated = 1;
        debug_mutex_unlock(&booster_daemon_mutex, "booster_daemon_mutex (stop, before_join)");
        
        pthread_join(booster_daemon_thread, NULL);
        
        debug_mutex_lock(&booster_daemon_mutex, "booster_daemon_mutex (stop, reset)");
        booster_daemon_thread_created = 0;
        booster_daemon_terminated = 0;
    }
    debug_mutex_unlock(&booster_daemon_mutex, "booster_daemon_mutex (stop, final)");
}
