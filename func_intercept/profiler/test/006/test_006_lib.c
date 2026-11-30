#include <sys/sdt.h>
// sdt is not compatible with naked:
// test_006_probe_3 stack begin 
// 
// Program terminated with signal SIGILL, Illegal instruction.
// void __attribute__((naked)) test_006_function()
void test_006_function()
{
    DTRACE_PROBE(test_006, test_006_probe_2);
    DTRACE_PROBE(test_006, test_006_probe_3);
}