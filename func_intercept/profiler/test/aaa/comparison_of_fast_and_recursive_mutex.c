#ifndef __USE_GNU
#   define __USE_GNU
#endif
#include <pthread.h>
#include <time.h>
#include <stdint.h>
#include <stdio.h>

/*
    Somehow PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP is not being defined.
*/
#ifndef PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP
# define PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP \
 { {  __PTHREAD_MUTEX_INITIALIZER (PTHREAD_MUTEX_RECURSIVE_NP) } }
#endif

int main()
{
    struct timespec ts_i;
    struct timespec ts_f;
    pthread_mutex_t fastmutex = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_t recmutex = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;

    int64_t n = 1000;
    while(n <= 1000000000) {

        printf("%1.0e", (double)n);
    
        clock_gettime(CLOCK_REALTIME, &ts_i);
        for(int64_t i = n; i > 0; --i) {
            pthread_mutex_lock(&fastmutex);
            pthread_mutex_unlock(&fastmutex);
            pthread_mutex_lock(&fastmutex);
            pthread_mutex_unlock(&fastmutex);
        }
        clock_gettime(CLOCK_REALTIME, &ts_f);
        printf(" %f",
            (double)
            ((1000000000LLU * ts_f.tv_sec + ts_f.tv_nsec) -
            (1000000000LLU * ts_i.tv_sec + ts_i.tv_nsec)) /
            n
        );

        clock_gettime(CLOCK_REALTIME, &ts_i);
        for(int64_t i = n; i > 0; --i) {
            pthread_mutex_lock(&recmutex);
            pthread_mutex_lock(&recmutex);
            pthread_mutex_unlock(&recmutex);
            pthread_mutex_unlock(&recmutex);
        }
        clock_gettime(CLOCK_REALTIME, &ts_f);
        printf(" %f\n",
            (double)
            ((1000000000LLU * ts_f.tv_sec + ts_f.tv_nsec) -
            (1000000000LLU * ts_i.tv_sec + ts_i.tv_nsec)) /
            n
        );

        n *= 10;
    }
}
