/*
To enable support for probing (macro DTRACE_PROBE):
    # https://sourceware.org/systemtap/wiki/AddingUserSpaceProbingToApps
    > sudo apt install systemtap systemtap-runtime systemtap-sdt-dev
*/
#include <stdlib.h>
#include <sys/sdt.h>
#include "test_006_lib.h"
int main()
{
    DTRACE_PROBE(test_006, test_006_probe_0);
    test_006_function();
    DTRACE_PROBE(test_006, test_006_probe_3);
    return 0;
}