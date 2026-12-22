#ifndef _GNU_SOURCE
#   define _GNU_SOURCE
#endif
#include <errno.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include <sys/stat.h>
#include <pthread.h>
#include <unistd.h>
#include "test_012_lib.h"
//------------------------------------------------------------------------------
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
//------------------------------------------------------------------------------
typedef struct {
    unsigned long call_count;
    unsigned long sleep_time_usec;
    pthread_t thread;
    const char *data_dir;
    pthread_barrier_t *barrier;
} test_012_thread_context_t;
//------------------------------------------------------------------------------
void *test_012_thread(void *thread_arg)
{
    test_012_thread_context_t *thread_context = (test_012_thread_context_t *) thread_arg;
    struct timespec ts_i;
    struct timespec ts_f;
    unsigned long d;
    unsigned long call_count = thread_context->call_count;
    unsigned long sleep_time_usec = thread_context->sleep_time_usec;

    char csv_path[1024];
    snprintf(csv_path, 1024, "%s/thread-%s-%d-%d-XXXXXX.csv",
        thread_context->data_dir,
        program_invocation_short_name,
        getpid(),
        gettid());
    int result = mkstemps(csv_path, 4);
    FILE *csv = fopen(csv_path, "w");
    pthread_barrier_wait(thread_context->barrier);
    //
    // The plots of the million points showed that the distribution seems to
    // be two approximate gamma distribution (just a guess) superimposed. The
    // addition of the barrier was the first attempt to remove the supposedly
    // superimposition. It did not work. Now there is a "warm up" call which
    // will be discarded for the same of statistical analysis. The goeal is
    // to remove the race of setting up the profiler log.
    //
    // The barrier and the warm-up call did not change the fact that when
    // the power profile is set to "performance" there is what seems to be
    // a superimposition of two gamma distribution curves.
    // With the power profile set to "power save" the curve is still far
    // from a gamma distribution, with the a long trailing flat part before
    // the typical bump of the supposedly gamma distribution.
    //
    test_012_warm_up();
    for(unsigned long i = 0; i < call_count; ++ i) {
        clock_gettime(CLOCK_REALTIME, &ts_i);
        d = test_012_function(sleep_time_usec);
        clock_gettime(CLOCK_REALTIME, &ts_f);
        fprintf(csv, "%ld,%llu,%llu,%lu\n",
            i,
            1000000000LLU * ts_i.tv_sec + ts_i.tv_nsec,
            1000000000LLU * ts_f.tv_sec + ts_f.tv_nsec,
            d
        );
    }
    fflush(csv);
    fclose(csv);
    return NULL;
}
//------------------------------------------------------------------------------
int main(int argc, char *argv[])
{
    unsigned long call_count = (unsigned long) get_argv_value(argc, argv, 1, 1, 10000, 100);
    unsigned long sleep_time_usec = (unsigned long) get_argv_value(argc, argv, 2, 0, 100000, 10000);
    unsigned long thread_count = (unsigned long) get_argv_value(argc, argv, 3, 1, 10000, 100);
    const char *data_dir = "/tmp";
    if(argc > 4) {
        struct stat sb;
        if(0 == stat(argv[4], &sb)) {
            if(S_ISDIR(sb.st_mode)) {
                if(0 == access(argv[4], W_OK)) {
                    data_dir = argv[4];
                }
            }
        }
    }
    // fprintf(stderr, "%lu %lu %lu %s\n", call_count, sleep_time_usec, thread_count, data_dir);
    test_012_thread_context_t *thread_contexts = calloc(thread_count, sizeof(test_012_thread_context_t));
    pthread_barrier_t barrier;
    pthread_barrier_init(&barrier, NULL, thread_count);
    for(unsigned long i = 0; i < thread_count; ++ i) {
        // fprintf(stderr, "i = %lu\n", i);
        thread_contexts[i].call_count = call_count;
        thread_contexts[i].sleep_time_usec = sleep_time_usec;
        thread_contexts[i].data_dir = data_dir;
        thread_contexts[i].barrier = &barrier;
        pthread_create(&(thread_contexts[i].thread), NULL, test_012_thread, &(thread_contexts[i]));
    }
    for(unsigned long i = 0; i < thread_count; ++ i) {
        pthread_join(thread_contexts[i].thread, NULL);
    }
    pthread_barrier_destroy(&barrier);
    free(thread_contexts);
    return 0;
}
//------------------------------------------------------------------------------
