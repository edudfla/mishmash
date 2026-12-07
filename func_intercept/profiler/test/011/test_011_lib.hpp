#pragma once
typedef struct {
    char a_char[100];
    int a_int[100];
} test_011_struct_t;
class test_011_class_a {
    public:
        virtual test_011_struct_t test_011_function_a(test_011_struct_t a_class_011_struct) const = 0;
        static test_011_class_a *create();
};
// https://stackoverflow.com/a/78821105
#ifdef test_011_lib_EXPORTS
template <typename T>
class __attribute__((visibility("default"))) test_011_class_b {
    public:
        T test_011_function_b(T test_011_function_b_input) const
        {
            T r;
            int j = sizeof(T::a_int) / sizeof(T::a_int[0]);
            for(int i = 0; i < j; ++ i) {
                r.a_int[i] = test_011_function_b_input.a_int[j - i - 1];
                r.a_int[j - i - 1] = test_011_function_b_input.a_int[i];
            }
            j = sizeof(T::a_char) / sizeof(T::a_char[0]);
            for(int i = 0; i < j; ++ i) {
                r.a_char[i] = test_011_function_b_input.a_char[j - i - 1];
                r.a_char[j - i - 1] = test_011_function_b_input.a_char[i];
            }
            return r;
        }
};
template class test_011_class_b<test_011_struct_t>;
#else
template <typename T>
class __attribute__((visibility("default"))) test_011_class_b {
    public:
        // T test_011_function_b(T test_011_function_b_input) const
        //
        // With optimization enabled (`-O`, `-O1`, `-O2`, etc.) and without
        // the `__attribute__((noinline))`, the call to `test_011_function_b`
        // in `test_011_main.cpp` is inlined to the empty version and the test
        // fails.
        //
        __attribute__((noinline)) T test_011_function_b(T test_011_function_b_input) const
        {
            T r;
            return r;
        }
};
extern template class test_011_class_b<test_011_struct_t>;
#endif
