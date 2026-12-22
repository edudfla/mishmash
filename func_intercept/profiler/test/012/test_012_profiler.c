#include <stddef.h>
#include "profiler.h"
//------------------------------------------------------------------------------
intercepted_function_t intercepted_functions[] = {
    {1,  NULL, "test_012_function"},
    {2,  NULL, "test_012_warm_up"},
    {0,  NULL, ""}
};
//------------------------------------------------------------------------------
void test_012_function()
{
    JUMP_TO_GENERIC_INTERCEPTOR(1);
}
//------------------------------------------------------------------------------
void test_012_warm_up()
{
    JUMP_TO_GENERIC_INTERCEPTOR(2);
}
//------------------------------------------------------------------------------
