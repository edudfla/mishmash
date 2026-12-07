/*
To enable support for probing (macro DTRACE_PROBE):
    # https://sourceware.org/systemtap/wiki/AddingUserSpaceProbingToApps
    > sudo apt install systemtap systemtap-runtime systemtap-sdt-dev
*/
#include <cstdlib>
#include <iostream>
#include <memory>
#include "test_011_lib.hpp"

void test_a()
{
    int diff_count;
    std::unique_ptr<test_011_class_a> a_object;
    a_object.reset(test_011_class_a::create());
    test_011_struct_t a_struct_in;
    int j = sizeof(a_struct_in.a_char) / sizeof(a_struct_in.a_char[0]);
    for(int i = 0; i < j; ++i) {
        a_struct_in.a_char[i] = static_cast<char>(' ' + i);
    }
    j = sizeof(a_struct_in.a_int) / sizeof(a_struct_in.a_int[0]);
    for(int i = 0; i < j; ++i) {
        a_struct_in.a_int[i] = static_cast<int>(' ' + i); // std::rand();
    }
    auto a_struct_out = a_object->test_011_function_a(a_struct_in);
    j = sizeof(a_struct_in.a_char) / sizeof(a_struct_in.a_char[0]);
    diff_count = 0;
    for(int i = 0; i < j; ++i) {
        if(a_struct_out.a_char[j - i - 1] != a_struct_in.a_char[i]) {
            ++ diff_count;
        }
    }
    std::cerr << (0 == diff_count ? "PASS" : "FAIL");
    std::cerr << " - a_object.test_011_function_a a_char" << " " << diff_count << std::endl;
    j = sizeof(a_struct_in.a_int) / sizeof(a_struct_in.a_int[0]);
    diff_count = 0;
    for(int i = 0; i < j; ++i) {
        if(a_struct_out.a_int[j - i - 1] != a_struct_in.a_int[i]) {
            ++ diff_count;
        }
    }
    std::cerr << (0 == diff_count ? "PASS" : "FAIL");
    std::cerr << " - a_object.test_011_function_a a_int" << " " << diff_count << std::endl;
}

void test_b()
{
    //
    // The template version fails with optimization.
    // Even when the `LD_PRELOAD` is not set (the profiler is absent).
    // Why?
    //
    int diff_count;
    test_011_class_b<test_011_struct_t> b_object;
    test_011_struct_t a_struct_in;
    int j = sizeof(a_struct_in.a_char) / sizeof(a_struct_in.a_char[0]);
    for(int i = 0; i < j; ++i) {
        a_struct_in.a_char[i] = static_cast<char>(' ' + i);
    }
    j = sizeof(a_struct_in.a_int) / sizeof(a_struct_in.a_int[0]);
    for(int i = 0; i < j; ++i) {
        a_struct_in.a_int[i] = static_cast<int>(' ' + i); // std::rand();
    }
    //
    // Somehow this call gets optimized out when optimization is on.
    // After checking with `-fopt-info-all` it appears that this function
    // is inlined using the empty template.
    // Solved by using attribute `__attribute__((noinline))` to the empty
    // definition in the template.
    //
    auto a_struct_out = b_object.test_011_function_b(a_struct_in);
    j = sizeof(a_struct_in.a_char) / sizeof(a_struct_in.a_char[0]);
    diff_count = 0;
    for(int i = 0; i < j; ++i) {
        if(a_struct_out.a_char[j - i - 1] != a_struct_in.a_char[i]) {
            ++ diff_count;
        }
    }
    std::cerr << (0 == diff_count ? "PASS" : "FAIL");
    std::cerr << " - a_object.test_011_function_b a_char" << " " << diff_count << std::endl;
    j = sizeof(a_struct_in.a_int) / sizeof(a_struct_in.a_int[0]);
    diff_count = 0;
    for(int i = 0; i < j; ++i) {
        if(a_struct_out.a_int[j - i - 1] != a_struct_in.a_int[i]) {
            ++ diff_count;
        }
    }
    std::cerr << (0 == diff_count ? "PASS" : "FAIL");
    std::cerr << " - a_object.test_011_function_b a_int" << " " << diff_count << std::endl;
}

int main()
{
    test_a();
    //
    // The template version fails with optimization.
    // Even when the `LD_PRELOAD` is not set (the profiler is absent).
    // Why?
    //
    test_b();
    return 0;
}
