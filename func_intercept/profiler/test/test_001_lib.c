#include <sys/sdt.h>
// sdt is not compatible with naked:
// test_001_probe_3 stack begin 
// 
// Program terminated with signal SIGILL, Illegal instruction.
// void __attribute__((naked)) test_001_function()
void test_001_function()
{
    DTRACE_PROBE(test_001, test_001_probe_2);
    DTRACE_PROBE(test_001, test_001_probe_3);
}