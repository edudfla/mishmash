#ifndef _GNU_SOURCE
#   define _GNU_SOURCE
#endif
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include "test_005_lib.h"
long get_argv_value(int argc, char *argv[], int argi, int min_val, int max_val, long def_val)
{
    if(argc <= argi) {
        return def_val;
    }
    long v;
    char *s;
    v = strtol(argv[argi], &s, 0);
    if('\0' != *s) {
        return def_val;
    }
    if(min_val > v) {
        return def_val;
    }
    if(max_val < v) {
        return def_val;
    }
    return v;
}
typedef struct {
    pthread_barrier_t *barrier;
    unsigned long call_count;
    unsigned long sleep_time_usec;
    pthread_t thread;
    int print;
} test_005_thread_context_t;
void *test_005_thread(void *thread_arg)
{
    test_005_thread_context_t *thread_context = (test_005_thread_context_t *) thread_arg;
    struct timespec ts_i;
    struct timespec ts_f;
    unsigned long d;
    unsigned long call_count = thread_context->call_count;
    unsigned long sleep_time_usec = thread_context->sleep_time_usec;
    int print = thread_context->print;
    for(unsigned long i = 0; i < call_count; ++ i) {
        clock_gettime(CLOCK_REALTIME, &ts_i);
        d = test_005_function(sleep_time_usec);
        clock_gettime(CLOCK_REALTIME, &ts_f);
        if(print) {
            printf("%d,%d,%ld,%llu,%llu,%lu\n",
                getpid(),
                gettid(),
                i,
                1000000000LLU * ts_i.tv_sec + ts_i.tv_nsec,
                1000000000LLU * ts_f.tv_sec + ts_f.tv_nsec,
                d
            );
        }
    }
    pthread_barrier_wait(thread_context->barrier);
    return NULL;
}
int main(int argc, char *argv[])
{
    unsigned long call_count = (unsigned long) get_argv_value(argc, argv, 1, 1, 1000, 100);
    unsigned long sleep_time_usec = (unsigned long) get_argv_value(argc, argv, 2, 0, 100000, 10000);
    unsigned long thread_count = (unsigned long) get_argv_value(argc, argv, 3, 1, 500, 100);
    test_005_thread_context_t *thread_contexts = calloc(thread_count, sizeof(test_005_thread_context_t));
    pthread_barrierattr_t barrier_attr;
    pthread_barrierattr_init(&barrier_attr);
    pthread_barrier_t barrier;
    pthread_barrier_init(&barrier, &barrier_attr, thread_count);
    pthread_attr_t threadattr;
    pthread_attr_init(&threadattr);
    for(unsigned long i = 0; i < thread_count - 1; ++ i) {
        thread_contexts[i].barrier = &barrier;
        thread_contexts[i].call_count = 1;
        thread_contexts[i].print = 0;
        thread_contexts[i].sleep_time_usec = 0;
        pthread_create(&(thread_contexts[i].thread), &threadattr, test_005_thread, &(thread_contexts[i]));
        //
        // Without this call to `usleep` the test fails prematurely without
        // error message.
        // It is known that it fails because nothing is printed, the number
        // of report files is less than the number or threads and some report
        // files are empty.
        //
        usleep(1000);
    }
    thread_contexts[thread_count - 1].barrier = &barrier;
    thread_contexts[thread_count - 1].call_count = call_count;
    thread_contexts[thread_count - 1].print = 1;
    thread_contexts[thread_count - 1].sleep_time_usec = sleep_time_usec;
    pthread_create(&(thread_contexts[thread_count - 1].thread), &threadattr, test_005_thread, &(thread_contexts[thread_count - 1]));
    for(unsigned long i = 0; i < thread_count; ++ i) {
        pthread_join(thread_contexts[i].thread, NULL);
    }
    pthread_barrier_destroy(&barrier);
    pthread_barrierattr_destroy(&barrier_attr);
    pthread_attr_destroy(&threadattr);
    free(thread_contexts);
    return 0;
}
