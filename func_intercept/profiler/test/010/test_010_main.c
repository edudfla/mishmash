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
#include "test_010_lib.h"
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
} test_010_thread_context_t;
//------------------------------------------------------------------------------
void *test_010_thread(void *thread_arg)
{
    test_010_thread_context_t *thread_context = (test_010_thread_context_t *) thread_arg;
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
    for(unsigned long i = 0; i < call_count; ++ i) {
        clock_gettime(CLOCK_REALTIME, &ts_i);
        d = test_010_function(sleep_time_usec);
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
    // usleep(1000000);
    return NULL;
}
//------------------------------------------------------------------------------
int main(int argc, char *argv[])
{
    unsigned long call_count = (unsigned long) get_argv_value(argc, argv, 1, 1, 1000000, 100);
    unsigned long sleep_time_usec = (unsigned long) get_argv_value(argc, argv, 2, 0, 1000000, 10000);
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
    test_010_thread_context_t *thread_contexts = calloc(thread_count, sizeof(test_010_thread_context_t));
    for(unsigned long i = 0; i < thread_count; ++ i) {
        // fprintf(stderr, "i = %lu\n", i);
        thread_contexts[i].call_count = call_count;
        thread_contexts[i].sleep_time_usec = sleep_time_usec;
        thread_contexts[i].data_dir = data_dir;
        pthread_create(&(thread_contexts[i].thread), NULL, test_010_thread, &(thread_contexts[i]));
        //
        // Without this call to `usleep` the test fails prematurely without
        // error message.
        // It is known that it fails because nothing is printed, the number
        // of report files is less than the number or threads, and some report
        // files are empty.
        //
        // usleep(1000);
    }
    for(unsigned long i = 0; i < thread_count; ++ i) {
        pthread_join(thread_contexts[i].thread, NULL);
    }
    // usleep(1000000);
    free(thread_contexts);
    return 0;
}
//------------------------------------------------------------------------------
