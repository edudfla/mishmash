/*
To enable support for probing (macro DTRACE_PROBE):
    # https://sourceware.org/systemtap/wiki/AddingUserSpaceProbingToApps
    > sudo apt install systemtap systemtap-runtime systemtap-sdt-dev
*/
#include <stdlib.h>
#include <sys/sdt.h>
#include "test_001_lib.h"
int main()
{
    DTRACE_PROBE(test_001, test_001_probe_0);
    test_001_function();
    DTRACE_PROBE(test_001, test_001_probe_3);
    return 0;
}