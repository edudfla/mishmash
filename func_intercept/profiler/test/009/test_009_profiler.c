#include <stddef.h>
#include "profiler.h"
//------------------------------------------------------------------------------
intercepted_function_t intercepted_functions[] = {
    {1,  NULL, "test_009_profiled_function"},
    {0,  NULL, ""}
};
//------------------------------------------------------------------------------
void test_009_profiled_function()
{
    JUMP_TO_GENERIC_INTERCEPTOR(1);
}
//------------------------------------------------------------------------------
