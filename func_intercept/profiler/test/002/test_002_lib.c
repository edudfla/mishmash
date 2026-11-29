#include <sys/sdt.h>
// sdt is not compatible with naked:
// test_002_probe_3 stack begin 
// 
// Program terminated with signal SIGILL, Illegal instruction.
// void __attribute__((naked)) test_002_function()
void test_002_function_inline()
{
    DTRACE_PROBE(test_002, test_002_probe_inline);
}
void test_002_function_reentrant()
{
    DTRACE_PROBE(test_002, test_002_probe_reentrant_before);
    test_002_function_inline();
    DTRACE_PROBE(test_002, test_002_probe_reentrant_after);
}
