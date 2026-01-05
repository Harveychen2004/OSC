#ifndef _BOOSTER_DAEMON_H_
#define _BOOSTER_DAEMON_H_

#include <unistd.h>
#include <pthread.h>

static pthread_t booster_daemon_thread;
static int booster_daemon_thread_created = 0;
static int booster_daemon_terminated = 0;
static pthread_mutex_t booster_daemon_mutex = PTHREAD_MUTEX_INITIALIZER;
static useconds_t booster_daemon_interval = 0;

void* booster_daemon_routine(void* arg);
void booster_daemon_start(useconds_t interval);
void booster_daemon_stop();

#endif
