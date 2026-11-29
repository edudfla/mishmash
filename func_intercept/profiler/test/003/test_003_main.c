/*
To enable support for probing (macro DTRACE_PROBE):
    # https://sourceware.org/systemtap/wiki/AddingUserSpaceProbingToApps
    > sudo apt install systemtap systemtap-runtime systemtap-sdt-dev
*/
#include <stdlib.h>
#include <sys/sdt.h>
#ifndef _GNU_SOURCE
#   define _GNU_SOURCE
#endif
#include <dlfcn.h>
#include "test_003_lib.h"
int main()
{
    dlopen("libtest_003_lib.so", RTLD_NOW);
    void (*test_003_function)() = dlsym(RTLD_DEFAULT, "test_003_function");
    DTRACE_PROBE(test_003, test_003_probe_0);
    test_003_function();
    DTRACE_PROBE(test_003, test_003_probe_3);
    return 0;
}
