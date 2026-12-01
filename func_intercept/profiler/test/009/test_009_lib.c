#include <time.h>
#include <unistd.h>
unsigned long test_009_profiled_function(unsigned long sleep_time_usec)
{
    struct timespec ts_i;
    struct timespec ts_f;
    clock_gettime(CLOCK_REALTIME, &ts_i);
    usleep(sleep_time_usec);
    clock_gettime(CLOCK_REALTIME, &ts_f);
    return (unsigned long) ((1000000000LLU * ts_f.tv_sec + ts_f.tv_nsec) - (1000000000LLU * ts_i.tv_sec + ts_i.tv_nsec));
}
unsigned long test_009_non_profiled_function(unsigned long sleep_time_usec)
{
    struct timespec ts_i;
    struct timespec ts_f;
    clock_gettime(CLOCK_REALTIME, &ts_i);
    usleep(sleep_time_usec);
    clock_gettime(CLOCK_REALTIME, &ts_f);
    return (unsigned long) ((1000000000LLU * ts_f.tv_sec + ts_f.tv_nsec) - (1000000000LLU * ts_i.tv_sec + ts_i.tv_nsec));
}
