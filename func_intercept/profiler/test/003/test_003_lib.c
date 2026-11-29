#include <sys/sdt.h>
// sdt is not compatible with naked:
// test_003_probe_3 stack begin 
// 
// Program terminated with signal SIGILL, Illegal instruction.
// void __attribute__((naked)) test_003_function()
void test_003_function()
{
    DTRACE_PROBE(test_003, test_003_probe_2);
    DTRACE_PROBE(test_003, test_003_probe_3);
}