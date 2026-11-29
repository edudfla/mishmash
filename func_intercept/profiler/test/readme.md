### 001 Basic interception test

Intercepts a function and verifies that the registers and stack is preserved by the prologue and epilogue.

### 002 Basic interception test reentrant

Basic test reentrant.
Intercepts a function that calls another intercepted function and verifies that the registers and stack is preserved by the prologue and epilogue. \
Only the first intercepted call shall be profiled.

### 003 Basic interception test dynamically loaded function

Ensures that functions loaded using `<lib handle> = dlopen()` and `dlsym(RTLD_DEFAULT, ...)` or `dlsym(RTLD_NEXT, ...)` are also intercepted. \
Notice that `dlsym(<lib_handle>, ...)` returns an address that cannot be intercepted (profiled).

