/*
To enable support for probing (macro DTRACE_PROBE):
    # https://sourceware.org/systemtap/wiki/AddingUserSpaceProbingToApps
    > sudo apt install systemtap systemtap-runtime systemtap-sdt-dev
*/
#include <stdlib.h>
#include <sys/sdt.h>
#include "test_002_lib.h"
int main()
{
    DTRACE_PROBE(test_002, test_002_probe_before);
    test_002_function_reentrant();
    DTRACE_PROBE(test_002, test_002_probe_after);
    return 0;
}
