// https://stackoverflow.com/a/78821105
#define test_011_lib_EXPORTS

#include "test_011_lib.hpp"
class test_011_class_a_a : public test_011_class_a {
    test_011_struct_t test_011_function_a(test_011_struct_t a_class_011_struct) const override
    {
        test_011_struct_t r;
        int j = sizeof(test_011_struct_t::a_int) / sizeof(test_011_struct_t::a_int[0]);
        for(int i = 0; i < j; ++ i) {
            r.a_int[i] = a_class_011_struct.a_int[j - i - 1];
            r.a_int[j - i - 1] = a_class_011_struct.a_int[i];
        }
        j = sizeof(test_011_struct_t::a_char) / sizeof(test_011_struct_t::a_char[0]);
        for(int i = 0; i < j; ++ i) {
            r.a_char[i] = a_class_011_struct.a_char[j - i - 1];
            r.a_char[j - i - 1] = a_class_011_struct.a_char[i];
        }
        return r;
    };
};
test_011_class_a *test_011_class_a::create()
{
    return new test_011_class_a_a();
}
