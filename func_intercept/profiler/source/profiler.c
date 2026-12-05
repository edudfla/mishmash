#include "profiler.h"
#ifndef _GNU_SOURCE
#   define _GNU_SOURCE
#endif
#include <dlfcn.h>
#include <errno.h>
#include <link.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
//------------------------------------------------------------------------------
extern char *program_invocation_short_name;
//------------------------------------------------------------------------------
#ifndef PROFILER_DATA_DIR
#   define PROFILER_DATA_DIR /tmp
#endif
#define STR_A(x) #x
#define STR_B(x) STR_A(x)
#ifndef PROFILE_LIST_INCREASE
#   define PROFILE_LIST_INCREASE 10
#endif
//------------------------------------------------------------------------------
extern intercepted_function_t intercepted_functions[];
//------------------------------------------------------------------------------
typedef struct {
#if 0 == PROFILE_LIST_INCREASE
#else
    pid_t thread_id;
    pthread_t thread_self;
#endif
    int function_index;
    void *actual_return_address;
    struct timespec last_entry_ts;
    FILE *csv;
} thread_profiler_t;
//------------------------------------------------------------------------------
#if 0 == PROFILE_LIST_INCREASE
static thread_profiler_t profiled_thread = {0};
#else
typedef struct thread_profiler_list {
    thread_profiler_t threads[PROFILE_LIST_INCREASE];
    struct thread_profiler_list *next_list;
} thread_profiler_list_t;
static size_t number_active_profiled_threads = 0;
static size_t profiled_threads_length = 0;
static thread_profiler_list_t *profiled_threads_list = NULL;
static pthread_mutex_t profiled_threads_mutex = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
#endif // #else #if 0 == PROFILE_LIST_INCREASE
//------------------------------------------------------------------------------
void __attribute__ ((constructor)) setup_profiler()
{
    intercepted_function_t *i_f = &(intercepted_functions[0]);
    while (i_f->function_index != 0) {
        i_f->function_target = dlsym(RTLD_NEXT, i_f->function_name);
        ++ i_f;
    }
#if 0 == PROFILE_LIST_INCREASE
    // SIGSEGV char csv_path[1024];
    // SIGSEGV snprintf(csv_path, 1024, STR_B(PROFILER_DATA_DIR) "/profiler-%s-%d-0-XXXXXX.csv",
    // SIGSEGV     program_invocation_short_name, getpid());
    // SIGSEGV int result = mkstemps(csv_path, 4);
    // SIGSEGV profiled_thread.csv = fopen(csv_path, "w");
#else
    number_active_profiled_threads = 0;
    profiled_threads_length = PROFILE_LIST_INCREASE;
    profiled_threads_list = calloc(1, sizeof(thread_profiler_list_t));
    // pthread_mutex_init(&profiled_threads_mutex, NULL);
#endif
}
//------------------------------------------------------------------------------
void __attribute__((destructor)) teardown_profiler()
{
#if 0 == PROFILE_LIST_INCREASE
    // SIGSEGV fflush(profiled_thread.csv);
    // SIGSEGV fclose(profiled_thread.csv);
#else
    //
    // TODO: confirm if this destructor is actually invoked.
    //
    pthread_mutex_lock(&profiled_threads_mutex);
    {
        thread_profiler_list_t *t_p_list = profiled_threads_list;
        thread_profiler_t *t_p_item = &(t_p_list->threads[0]);
        size_t t_i = 0;
        int t_p_item_count_down = PROFILE_LIST_INCREASE;
        while(t_i < number_active_profiled_threads) {
            if (NULL != t_p_item->csv) {
                fflush(t_p_item->csv);
                fclose(t_p_item->csv);
            }
            t_i ++;
            t_p_item ++;
            t_p_item_count_down --;
            if(0 == t_p_item_count_down) {
                //
                // TODO: free the past chunk?
                //
                if(NULL == t_p_list->next_list) {
                    break;
                }
                t_p_item_count_down = PROFILE_LIST_INCREASE;
                t_p_list = t_p_list->next_list;
                t_p_item = &(t_p_list->threads[0]);
            }
        }
    }
    //
    // Not tearing down everything to avoid unexpected failures in cases where
    // main finishes before all the other threads.
    //
    // free(profiled_threads);
    pthread_mutex_unlock(&profiled_threads_mutex);
    // pthread_mutex_destroy(&profiled_threads_mutex);
#endif
}
#if 0 == PROFILE_LIST_INCREASE
//
// It turns out that if the file is opened in one thread and accessed in other
// thread a SIGSEGV is thrown.
// Because of that the single threaded version of find_thread_context cannot
// be as simple as a macro.
//
// SIGSEGV: #define find_thread_context() (&profiled_thread)
static thread_profiler_t* find_thread_context()
{
    if(NULL == profiled_thread.csv) {
        char csv_path[1024];
        snprintf(csv_path, 1024, STR_B(PROFILER_DATA_DIR) "/profiler-%s-%d-%d-XXXXXX.csv",
            program_invocation_short_name, getpid(), gettid());
        int result = mkstemps(csv_path, 4);
        profiled_thread.csv = fopen(csv_path, "w");
    }
    return &profiled_thread;
}
#else
//------------------------------------------------------------------------------
// static void cleanup_thread(void *arg)
// {
//     thread_profiler_t *t_p = (thread_profiler_t *)arg;
//     fflush(t_p->csv);
//     fclose(t_p->csv);
//     memset(t_p, 0, sizeof(thread_profiler_t));
// }
//------------------------------------------------------------------------------
static thread_profiler_t* setup_thread(pid_t thread_id, thread_profiler_t *t_p)
{
    t_p->thread_id = thread_id;
    t_p->thread_self = pthread_self();
    char csv_path[1024];
    // memset(csv_path, 0, 1024);
    snprintf(csv_path, 1024, STR_B(PROFILER_DATA_DIR) "/profiler-%s-%d-%d-XXXXXX.csv",
        program_invocation_short_name, getpid(), gettid());
        // "0", 0, 0);
    // strncpy(csv_path, STR_B(PROFILER_DATA_DIR) "/profiler-XXXXXX.csv", 1024);
    int result = mkstemps(csv_path, 4);
    t_p->csv = fopen(csv_path, "w");
#if 1 == DEBUG_MT_ISSUES
    pthread_mutex_lock(&profiled_threads_mutex);
    {
        fprintf(stderr, "%d %d %p %s\n", getpid(), thread_id, t_p->csv, csv_path);
    }
    pthread_mutex_unlock(&profiled_threads_mutex);
#endif
    //
    // `pthread_cleanup_push` was not useful to ensure the flush of profiler
    // data automatically when the thread finishes.
    // That means that there is not simple way to avoid the increased overhead
    // for the scenarios where `PROFILER_FLUSH_EVERY_RECORD` needs to be  set
    // to 1 in order to ensure the integrity of the profiler data file.
    //
    // pthread_cleanup_push(cleanup_thread, t_p);
    // pthread_cleanup_pop(0);
    return t_p;
}
//------------------------------------------------------------------------------
static void teardown_thread(thread_profiler_t *t_p)
{
    fflush(t_p->csv);
    fclose(t_p->csv);
#if 1 == DEBUG_MT_ISSUES
    pthread_mutex_lock(&profiled_threads_mutex);
    {
        fprintf(stderr, "%d %d profiler data closed\n", getpid(), gettid());
    }
    pthread_mutex_unlock(&profiled_threads_mutex);
#endif
    pthread_mutex_lock(&profiled_threads_mutex);
    memset(t_p, 0, sizeof(thread_profiler_t));
    pthread_mutex_unlock(&profiled_threads_mutex);
}
//------------------------------------------------------------------------------
static thread_profiler_t* find_first_idle_thread_context()
{
    thread_profiler_list_t *t_p_list = profiled_threads_list;
    thread_profiler_t *t_p_item = &(t_p_list->threads[0]);
    size_t t_i = 0;
    int t_p_item_count_down = PROFILE_LIST_INCREASE;
    while(t_i < number_active_profiled_threads) {
#if 1 == DEBUG_MT_ISSUES
        pthread_mutex_lock(&profiled_threads_mutex);
        {
            fprintf(stderr, "%d %d %zd %zd %p A\n", getpid(), gettid(), t_i, number_active_profiled_threads, t_p_item);
        }
        pthread_mutex_unlock(&profiled_threads_mutex);
#endif
        if(0 == t_p_item->thread_id) {
            //
            // teardown_thread called in between.
            //
            return t_p_item;
        }
        if(EBUSY != pthread_tryjoin_np(t_p_item->thread_self, NULL)) {
            // Found a slot for a thread which is finished.
            // Tear down the old finished thread and reuse the slot.
            teardown_thread(t_p_item);
            //
            // Here would be one of the points to check for too many non
            // adjacent slots. The worst case would be a slot with index
            // 1 being reused, all slots between index 2 and index
            // (number_active_profiled_threads - 2) being idle (threads
            // finished) and the slot with index
            // (number_active_profiled_threads - 1) with an active thread.
            //
            // It could also be that by some unfortunate coincidence the
            // first slot always end up being used by an ephemeral thread
            // and each time the ephemeral thread finishes all the list is
            // scanned in search for non contiguous slots.
            // That would incur in large overhead for that ephemeral thread.
            //
            // As of now the removal of non adjacencies is considered a
            // premature optimization.
            //
            return t_p_item;
        }
        t_i ++;
        t_p_item ++;
        t_p_item_count_down --;
        if(0 == t_p_item_count_down) {
            if(NULL == t_p_list->next_list) {
                break;
            }
            t_p_item_count_down = PROFILE_LIST_INCREASE;
            t_p_list = t_p_list->next_list;
            t_p_item = &(t_p_list->threads[0]);
        }
    }
    return NULL;
}
static thread_profiler_t *find_thread_context_0(void)
{
    pid_t thread_id = gettid();
    thread_profiler_list_t *t_p_list = profiled_threads_list;
    thread_profiler_t *t_p_item = &(t_p_list->threads[0]);
    size_t t_i = 0;
    int t_p_item_count_down = PROFILE_LIST_INCREASE;
    while(t_i < number_active_profiled_threads) {
#if 1 == DEBUG_MT_ISSUES
        pthread_mutex_lock(&profiled_threads_mutex);
        {
            fprintf(stderr, "%d %d %zd %zd %d B\n", getpid(), gettid(), t_i, number_active_profiled_threads, t_p_item->thread_id);
        }
        pthread_mutex_unlock(&profiled_threads_mutex);
#endif
        if(thread_id == t_p_item->thread_id) {
            if (pthread_equal(t_p_item->thread_self, pthread_self())) {
                //
                // Found.
                //
                return t_p_item;
            } else {
                // Just in case.
                // The thread_id is out of sync with the thread_self.
                // This is not expected.
                teardown_thread(t_p_item);
                return setup_thread(thread_id, t_p_item);
            }
        }
        t_i ++;
        t_p_item ++;
        t_p_item_count_down --;
        if(0 == t_p_item_count_down) {
            if(NULL == t_p_list->next_list) {
                //
                // Keep the values for later use:
                //   1. t_i
                //   2. t_p_item
                //   3. t_p_list
                //
                break;
            }
            t_p_item_count_down = PROFILE_LIST_INCREASE;
            t_p_list = t_p_list->next_list;
            t_p_item = &(t_p_list->threads[0]);
        }
    }
    //
    // Not found.
    // New thread.
    //
    if (t_i < profiled_threads_length) {
        // New thread added at the end of the list.
        number_active_profiled_threads ++;
        return setup_thread(thread_id, t_p_item);
    }
    //
    // No space available for a new thread.
    //
    thread_profiler_t * first_idle_thread_context = find_first_idle_thread_context();
    if(NULL != first_idle_thread_context) {
        return setup_thread(thread_id, first_idle_thread_context);
    }
    //
    // Need to reserve space for the new thread.
    //
    t_p_list->next_list = calloc(1, sizeof(thread_profiler_list_t));
    profiled_threads_length += PROFILE_LIST_INCREASE;
    //
    // number_active_profiled_threads never decreases.
    //
    number_active_profiled_threads ++;
    return setup_thread(thread_id, &(t_p_list->next_list->threads[0]));

#if 0





    thread_profiler_t *t_p_i = &(profiled_threads[0]);
    size_t t_i = 0;
    while(t_i < number_active_profiled_threads) {
        if(thread_id == t_p_i->thread_id) {
            if (pthread_equal(t_p_i->thread_self, pthread_self())) {
                return t_p_i;
            } else {
                // Just in case.
                // The thread_id is out of sync with the thread_self.
                // This is not expected.
                teardown_thread(t_p_i);
                return setup_thread(thread_id, t_p_i);
            }
        }
        t_i ++;
        t_p_i ++;
    }
    if (t_i < profiled_threads_length) {
        // New thread added at the end of the list.
        number_active_profiled_threads ++;
        return setup_thread(thread_id, t_p_i);
    }
    // No free space.
    // Tries to find unused slots by activity (best guess).
    t_p_i = &(profiled_threads[0]);
    t_i = 0;
    while(t_i < number_active_profiled_threads) {
        if (EBUSY != pthread_tryjoin_np(t_p_i->thread_self, NULL)) {
            // Found a slot for a thread which is finished.
            // Tear down the old finished thread and reuse the slot.
            teardown_thread(t_p_i);
            //
            // Here would be one of the points to check for too many non
            // adjacent slots. The worst case would be a slot with index
            // 1 being reused, all slots between index 2 and index
            // (number_active_profiled_threads - 2) being idle (threads
            // finished) and the slot with index
            // (number_active_profiled_threads - 1) with an active thread.
            //
            // It could also be that by some unfortunate coincidence the
            // first slot always end up being used by an ephemeral thread
            // and each time the ephemeral thread finishes all the list is
            // scanned in search for non contiguous slots.
            // That would incur in large overhead for that ephemeral thread.
            //
            // As of now the removal of non adjacencies is considered a
            // premature optimization.
            //
            return setup_thread(thread_id, t_p_i);
        }
        t_i ++;
        t_p_i ++;
    }
    // List is full.
    // Grows the list.
    pthread_mutex_lock(&profiled_threads_mutex);
    {
        profiled_threads_length += PROFILE_LIST_INCREASE;
        profiled_threads = reallocarray(profiled_threads, profiled_threads_length, sizeof(thread_profiler_t));
    }
    pthread_mutex_unlock(&profiled_threads_mutex);
    number_active_profiled_threads ++;
    return setup_thread(thread_id, &(profiled_threads[number_active_profiled_threads - 1]));
#endif
}
static thread_profiler_t* find_thread_context(void)
{
    pthread_mutex_lock(&profiled_threads_mutex);
    thread_profiler_t *result = find_thread_context_0();
    pthread_mutex_unlock(&profiled_threads_mutex);
    return result;
}
#endif
//------------------------------------------------------------------------------
//
// During tests it was seen the exception like:
// Program received signal SIGSEGV, Segmentation fault.
// 0x00007ffff7fc24ba in __GI__dl_catch_exception (exception=exception@entry=0x7fffffffd778,
//     operate=0x7ffff7e64995 <dlopen_doit>, args=0x7fffffffd818) at ./elf/dl-catch.c:233
// The reason seems to be that the stack pointer gets misaligned.
// For the exception disappear an extra push has to be added.
// Apparently the stack pointer has to be an integer multiple of 16.
// Then rdx was pushed.
//
// Inspired in SAVE_ARGS_IRQ
//
// The one or two extra pushes of rbp have two purposes:
//   1. keeps the value in rsp as a multiple integer of 16 (so always an even
//      number of push operations). This is because many system library calls
//      require the alignment of rsp as integer multiple of 16. If the rsp is
//      not an integer multiple of 16 a SIGSEGV (Address boundary error) may
//      be issued. Those extra elements are not removed by the counterpart
//      macro ISR_LIKE_RESTORE_STATE. Those extra pushed rbp need to be
//      removed on a case by case basis.
//   2. reserve an extra slot in the stack to store the jump address. All the
//      jumps are done through instruction ret to avoid touching any register
//      after restoring the register and before doing the jump (the ret instruction
//      allows to store the destination address in the stack).
//
#define ISR_LIKE_SIZE_WITH_EXTRA (16*8)
//
// Undo the ISR_LIKE_SAVE_STATE:
//
#define ISR_LIKE_RESTORE_STATE \
    asm volatile ( \
        "\tpop %%r15\n" \
        "\tpop %%r14\n" \
        "\tpop %%r13\n" \
        "\tpop %%r12\n" \
        "\tpop %%r11\n" \
        "\tpop %%r10\n" \
        "\tpop %%r9\n" \
        "\tpop %%r8\n" \
        "\tpop %%rax\n" \
        "\tpop %%rbx\n" \
        "\tpop %%rcx\n" \
        "\tpop %%rdx\n" \
        "\tpop %%rsi\n" \
        "\tpop %%rdi\n" \
        "\tpopfq\n" \
        : \
    )
//------------------------------------------------------------------------------
//
// Possible regex to list the C++ functions:
// > objdump -T ~/bin/lib_a_bin/liblib_a_cpp.so | rg -e '(?-u) g    DF .text\t'
//
// function_interceptor is never called directly.
// instead the interceptors jump to it.
// the context is preserved with the return addres and the frame pointer.
// the stack is kept untouched to allow the transparent interception.
//
typedef struct {
    intercepted_function_t *i_f;
    void *n_t_f_t; // this contains the address of the local implementation ("not the function target")
} dl_iterate_phdr_callback_data_t;
int dl_iterate_phdr_callback(struct dl_phdr_info *info, size_t size, void *data)
{
    int result = 0;
    dl_iterate_phdr_callback_data_t *d_i_p_c_d = (dl_iterate_phdr_callback_data_t *)data;
    void *candidate_lib_handler = dlopen(info->dlpi_name, RTLD_NOW);
    if (NULL != candidate_lib_handler) {
        void *candidate_func_ptr = dlsym(candidate_lib_handler, d_i_p_c_d->i_f->function_name);
        if (NULL != candidate_func_ptr) {
            if (d_i_p_c_d->n_t_f_t != candidate_func_ptr) {
                //
                // Found a runtime loaded library which implements the
                // intercepted function.
                //
                d_i_p_c_d->i_f->function_target = candidate_func_ptr;
                result = 1;
            }
        }
        dlclose(candidate_lib_handler);
    }
    return result;
}
void profiler_epilogue();
void profiler_prologue(int function_index)
{
#if 1 == DEBUG_MT_ISSUES
    pthread_mutex_lock(&profiled_threads_mutex);
    {
        fprintf(stderr, "%d %d entering prologue\n", getpid(), gettid());
    }
    pthread_mutex_unlock(&profiled_threads_mutex);
#endif
    //
    // This function runs in the context of the callee.
    // It has two stack frames though.
    // The first stack frame is of the function which is intercepting the
    // actual target function.
    // The second stack frame if for this function.
    // Both stack frames shall be discarded before jumping to the actual
    // target function.
    //
    thread_profiler_t *t_p = find_thread_context();
    intercepted_function_t *i_f = &(intercepted_functions[function_index - 1]);
    if(NULL == i_f->function_target) {
        //
        #ifdef ENFORCE_STACK_POINTER_ALIGNMENT
        // Ensures RSP is 16 byte aligned.
        // It was seen in practice that if the content of RSP is not an
        // integer multiple of 16 before calling dl_iterate_phdr, a "SIGSEGV"
        // (address boundary error) excetption is thrown.
        //
        int restore_rsp = 0;
        asm volatile goto (
            "\ttest $0xF,%%rsp\n"
            "\tjz %l[rsp_content_is_integer_multiple_of_16]\n"
            "\tpush $0x0\n"
            :
            :
            :
            : rsp_content_is_integer_multiple_of_16
        );
        restore_rsp = 1;
        #endif
        rsp_content_is_integer_multiple_of_16:;
        dl_iterate_phdr_callback_data_t d_i_p_c_d;
        d_i_p_c_d.i_f = i_f;
        d_i_p_c_d.n_t_f_t = dlsym(RTLD_DEFAULT, i_f->function_name);
        dl_iterate_phdr(dl_iterate_phdr_callback, &d_i_p_c_d);
        #ifdef ENFORCE_STACK_POINTER_ALIGNMENT
        if(1 == restore_rsp) {
            asm volatile (
                "\tpop %%rax\n"
                :
            );
        }
        #endif
    }
    //
    // Checks if there is no other active call.
    //
    if (0 != t_p->function_index) {
        //
        // Reentrant call.
        // It may be that the caller doesn't care about rbp.
        // It may be that the caler does care about rbp.
        // So the original rbp must be restored before calling the actual
        // function.
        //
        void *r0 = i_f->function_target;
        asm volatile (
            "\tmov (%%rbp),%%rbx\n" // Top of the stack on intercepted function entry.

            "\tmov (%%rbx),%%rcx\n"
            "\tmov %%rcx,-8(%%rbx)\n"   // Moves the saved rbp from the caller.
            "\tmov %0,(%%rbx)\n"    // Sets the address to jump as the actuall invoked function.
                                    // This will allow the use of ret do call the original function.
                                    // Notice that the space being used here is one of the extras.
            :
            : "r" (r0)
        );

        asm volatile (
            "\tmov (%%rbp),%%rsp\n" // Unwinds the stack to the what the actual function would
                                    // see if the actuall function was invoked directly.
            "\tsub %0,%%rsp\n"      // Positions in the point where the backup of the registers are.
            :
            : "n" (ISR_LIKE_SIZE_WITH_EXTRA)
        );
        ISR_LIKE_RESTORE_STATE;     // Restore the register values
        asm volatile (
            "\tpop %%rbp\n"
            "\tret\n"               // A jmp disguised as a ret.
                                    // This goes to the original function.
            :
        );
    }
    //
    // This thread context is "locked" (reentrant call detection mechanism).
    //
    t_p->function_index = function_index;
    //
    // 1. Saves the actual return address.
    //    The saved value will later be used in profiler_epilogue.
    //    Notice that there is no need of a mutex because the context is per thread.
    // 2. Replaces the return address with profiler_epilogue.
    // 3. Jumps to the actual function using ret.
    //    The usage if ret, although misleading, allows the jump without the need
    //    to touch any register before the jump.
    //
    void *r0;
    void *r1;
    asm volatile (
        "\tmov (%%rbp),%%rbx\n"
        "\tmov 8(%%rbx),%0\n"   // Saves original call return address.
        : "=r" (r0)
    );
    t_p->actual_return_address = r0;
    r0 = profiler_epilogue;
    r1 = i_f->function_target;
    asm volatile (
        "\tmov (%%rbp),%%rbx\n"
        "\tmov %0,8(%%rbx)\n"   // Sets new return address to profiler_epilogue.
        "\tmov (%%rbx),%%rcx\n" // Moves the pushed rbp one position down.
        "\tmov %%rcx,-8(%%rbx)\n"
        "\tmov %1,(%%rbx)\n"    // Sets destination to the actuall function being intercepted
                                // (uses ret to jump to it). Overwrites originally saved rbp.
        :
        : "r" (r0)
        , "r" (r1)
    );
    clock_gettime(CLOCK_REALTIME, &(t_p->last_entry_ts));
    asm volatile (
        "\tmov (%%rbp),%%rsp\n" // Unwinds the stack to the what the actual function would
                                // see if the actual function was invoked directly.
        "\tsub %0,%%rsp\n"      // Positions in the point where the backup of the registers are.
        :
        : "n" (ISR_LIKE_SIZE_WITH_EXTRA)
    );
    ISR_LIKE_RESTORE_STATE;     // Restore the register values
    asm volatile (
        "\npop %%rbp\n"
        "\tret\n"               // A jmp disguised as a ret.
                                // This goes to the original function.
        :
    );
}
void profiler_epilogue_0()
{
    struct timespec last_exit_ts;
    clock_gettime(CLOCK_REALTIME, &last_exit_ts);
#if 1 == DEBUG_MT_ISSUES
    pthread_mutex_lock(&profiled_threads_mutex);
    {
        fprintf(stderr, "%d %d entering epilogue\n", getpid(), gettid());
    }
    pthread_mutex_unlock(&profiled_threads_mutex);
#endif
    thread_profiler_t *t_p = find_thread_context();
    fprintf(t_p->csv, "%d,%lu%09lu,%lu%09lu\n",
        t_p->function_index,
        t_p->last_entry_ts.tv_sec, t_p->last_entry_ts.tv_nsec,
        last_exit_ts.tv_sec, last_exit_ts.tv_nsec);
#if PROFILER_FLUSH_EVERY_RECORD == 1
    fflush(t_p->csv);
#endif
    //
    // This thread context is "unlocked" (reentrant call detection mechanism).
    //
    t_p->function_index = 0;
    void *r0 = t_p->actual_return_address;
    //
    // The frame pointer of profiler_epilogue is incomplete.
    // That is because profiler_epilogue is injected as a return address.
    // Then it reaches to profiler_epilogue with a ret.
    // Therefore the caller return address is not pushed to the stack.
    // Hence the absence of the usual offset "8(%%rbx)".
    // To avoid loss the rbp needs to be moved downwards first.
    //
    asm volatile (
        "\tmov (%%rbp),%%rbx\n"
        "\tmov (%%rbx),%%rcx\n"
        "\tmov %%rcx,-8(%%rbx)\n"
        "\tmov %0,(%%rbx)\n"    // Restores original call return address.
        :
        : "r" (r0)
    );
}
void profiler_epilogue()
{
    //
    // This is as if it runs in the context of the caller.
    // Reaches here through a return instruction.
    // Still has the frame pointer decoration.
    // RSP diverges from RBP because of the local variables.
    // The restore sequence differs from profiler_prologue.
    //
    ISR_LIKE_SAVE_STATE;
    //
    // The original body of the function was partially moved to a separate
    // function to ensure predictability for the stack.
    // Looking to the disassembled code, it seems that the techique worked.
    // The trade off is larger error with respect to the accuracy of the time
    // measurement and larger overhead.
    //
    profiler_epilogue_0();
    ISR_LIKE_RESTORE_STATE;    // Restore the register values
    //
    // Nothing necessary here.
    // GCC will automatically add the required code:
    // pop %rbp
    // ret
}
//------------------------------------------------------------------------------
