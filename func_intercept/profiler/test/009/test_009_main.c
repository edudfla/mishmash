#ifndef _GNU_SOURCE
#   define _GNU_SOURCE
#endif
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include "test_009_lib.h"

void *test_009_thread(void *thread_arg)
{
    test_009_profiled_function(10000);
    return NULL;
}

int main(int argc, char *argv[])
{
    pthread_t thread;
    pthread_create(&thread, NULL, test_009_thread, NULL);
    usleep(20000);
    test_009_non_profiled_function(10000);
    return 0;
}
