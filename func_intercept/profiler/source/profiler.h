#pragma once
//------------------------------------------------------------------------------
#define ISR_LIKE_SAVE_STATE \
    asm volatile ( \
        "\tpush %%rbp\n" \
        "\tpush %%rbp\n" \
        "\tpush %%rdi\n" \
        "\tpush %%rsi\n" \
        "\tpush %%rdx\n" \
        "\tpush %%rcx\n" \
        "\tpush %%rbx\n" \
        "\tpush %%rax\n" \
        "\tpush %%r8\n" \
        "\tpush %%r9\n" \
        "\tpush %%r10\n" \
        "\tpush %%r11\n" \
        "\tpush %%r12\n" \
        "\tpush %%r13\n" \
        "\tpush %%r14\n" \
        "\tpush %%r15\n" \
        : \
    )
//------------------------------------------------------------------------------
extern void profiler_prologue(int function_index); 
#define JUMP_TO_GENERIC_INTERCEPTOR(function_index) \
    ISR_LIKE_SAVE_STATE; \
    profiler_prologue(function_index)
//------------------------------------------------------------------------------
typedef struct {
    const int function_index;
    void *function_target;
    const char const*function_name;
} intercepted_function_t;
//------------------------------------------------------------------------------
