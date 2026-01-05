#ifndef _BOOSTER_DAEMON_H_
#define _BOOSTER_DAEMON_H_

#include <unistd.h>
#include <pthread.h>

extern pthread_t booster_daemon_thread;
extern int booster_daemon_thread_created;
extern int booster_daemon_terminated;
extern pthread_mutex_t booster_daemon_mutex;
extern useconds_t booster_daemon_interval;

void* booster_daemon_routine(void* arg);
void booster_daemon_start(useconds_t interval);
void booster_daemon_stop();

#endif
