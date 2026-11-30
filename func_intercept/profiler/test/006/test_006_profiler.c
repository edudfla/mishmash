#include <stddef.h>
#include "profiler.h"
//------------------------------------------------------------------------------
intercepted_function_t intercepted_functions[] = {
    {1,  NULL, "test_006_function"},
    {0,  NULL, ""}
};
//------------------------------------------------------------------------------
void test_006_function()
{
    JUMP_TO_GENERIC_INTERCEPTOR(1);
}
//------------------------------------------------------------------------------
