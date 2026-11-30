#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include "test_007_lib.h"
int main(int argc, char *argv[])
{
    long call_count = 100;
    unsigned long sleep_time_usec = 10000;
    if(argc >= 2) {
        long c;
        char *s;
        c = strtol(argv[1], &s, 0);
        if('\0' == *s) {
            if(0 < c) {
                call_count = c;
                // fprintf(stderr, "call_count = %ld\n", call_count);
            }
        }
    }
    if(argc >= 3) {
        unsigned long u;
        char *s;
        u = strtoul(argv[2], &s, 0);
        if('\0' == *s) {
            if(0 <= u) {
                sleep_time_usec = u;
                // fprintf(stderr, "sleep_time_used = %lu\n", sleep_time_usec);
            }
        }
    }
    struct timespec ts_i;
    struct timespec ts_f;
    unsigned long d;
    for(long i = 0; i < call_count; ++ i) {
        clock_gettime(CLOCK_REALTIME, &ts_i);
        d = test_007_function(sleep_time_usec);
        clock_gettime(CLOCK_REALTIME, &ts_f);
        printf("%ld,%llu,%llu,%lu\n",
            i,
            1000000000LLU * ts_i.tv_sec + ts_i.tv_nsec,
            1000000000LLU * ts_f.tv_sec + ts_f.tv_nsec,
            d
        );
    }
    return 0;
}
