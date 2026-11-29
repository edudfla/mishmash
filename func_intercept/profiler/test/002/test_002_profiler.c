#include <stddef.h>
#include "profiler.h"
//------------------------------------------------------------------------------
intercepted_function_t intercepted_functions[] = {
    {1,  NULL, "test_002_function_inline"},
    {2,  NULL, "test_002_function_reentrant"},
    {0,  NULL, ""}
};
//------------------------------------------------------------------------------
void test_002_function_inline()
{
    JUMP_TO_GENERIC_INTERCEPTOR(1);
}
//------------------------------------------------------------------------------
void test_002_function_reentrant()
{
    JUMP_TO_GENERIC_INTERCEPTOR(2);
}
//------------------------------------------------------------------------------
