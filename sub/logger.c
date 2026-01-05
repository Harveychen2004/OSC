#include "logger.h"
#include "utilities.h"

#include <pthread.h>
#include <stdio.h>

#include <assert.h>
#include <time.h>

pthread_mutex_t logger_mutex;
unsigned long long message_counter = 0;
static int logger_stream_enabled = 0;
static int debug_stream_enabled = 0;
static int priority_stream_enabled = 0;

// start logger system
void logger_start(int logger_stream, int debug_stream, int priority_stream) {
    pthread_mutex_init(&logger_mutex, NULL);
    message_counter = 0;
    
    logger_stream_enabled = logger_stream;
    debug_stream_enabled = debug_stream;
    priority_stream_enabled = priority_stream;
}

void logger_stop() {
    pthread_mutex_destroy(&logger_mutex);
    logger_stream_enabled = 0;
    debug_stream_enabled = 0;
    priority_stream_enabled = 0;
}

// write log message with counter
void logger_write(char const* message) {
    assert(message != NULL);
    if (!logger_stream_enabled) { return; }
    
    time_t now = time(NULL);
    struct tm tm_result;
    struct tm *tm_now = localtime_r(&now, &tm_result);
    
    pthread_mutex_lock(&logger_mutex);
    message_counter++;
    fprintf(stdout, "%llu : %02d:%02d:%02d : [Log] %s\n", message_counter, tm_now->tm_hour, tm_now->tm_min, tm_now->tm_sec, message);
    pthread_mutex_unlock(&logger_mutex);
}

void debug_write(char const* message) {
    assert(message != NULL);
    if (!debug_stream_enabled) { return; }
    
    time_t now = time(NULL);
    struct tm tm_result;
    struct tm *tm_now = localtime_r(&now, &tm_result);
    
    pthread_mutex_lock(&logger_mutex);
    message_counter++;
    fprintf(stdout, "%llu : %02d:%02d:%02d : [Debug] %s\n", message_counter, tm_now->tm_hour, tm_now->tm_min, tm_now->tm_sec, message);
    pthread_mutex_unlock(&logger_mutex);
}

void priority_write(char const* message) {
    assert(message != NULL);
    if (!priority_stream_enabled) { return; }
    
    time_t now = time(NULL);
    struct tm tm_result;
    struct tm *tm_now = localtime_r(&now, &tm_result);
    
    pthread_mutex_lock(&logger_mutex);
    message_counter++;
    fprintf(stdout, "%llu : %02d:%02d:%02d : [Priority] %s\n", message_counter, tm_now->tm_hour, tm_now->tm_min, tm_now->tm_sec, message);
    pthread_mutex_unlock(&logger_mutex);
}
