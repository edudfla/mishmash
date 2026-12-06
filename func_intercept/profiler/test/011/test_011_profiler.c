#include <stddef.h>
#include "profiler.h"
//------------------------------------------------------------------------------
intercepted_function_t intercepted_functions[] = {
    {1,  NULL, "_ZNK18test_011_class_a_a19test_011_function_aE17test_011_struct_t"},
    {2,  NULL, "_ZNK16test_011_class_bI17test_011_struct_tE19test_011_function_bES0_"},
    {0,  NULL, ""}
};
//------------------------------------------------------------------------------
void _ZNK18test_011_class_a_a19test_011_function_aE17test_011_struct_t()
{
    JUMP_TO_GENERIC_INTERCEPTOR(1);
}
//------------------------------------------------------------------------------
void _ZNK16test_011_class_bI17test_011_struct_tE19test_011_function_bES0_()
{
    JUMP_TO_GENERIC_INTERCEPTOR(2);
}
//------------------------------------------------------------------------------
