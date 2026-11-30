### 000 Pre requisites
1. [gdb](https://www.sourceware.org/gdb/)
2. [gcc](https://gcc.gnu.org/)
3. [ripgrep](https://ripgrep.dev/)
4. [fish shell](https://fishshell.com/)
5. [sqlite](https://sqlite.org/)
6. [SystemTap](https://sourceware.org/systemtap/wiki/AddingUserSpaceProbingToApps)

### 001 Basic interception test

Intercepts a function and verifies that the registers and stack is preserved by the prologue and epilogue.

### 002 Basic interception test reentrant

Basic test reentrant.
Intercepts a function that calls another intercepted function and verifies that the registers and stack is preserved by the prologue and epilogue. \
Only the first intercepted call shall be profiled.

### 003 Basic interception test dynamically loaded function

Ensures that functions loaded using `<lib handle> = dlopen()` and `dlsym(RTLD_DEFAULT, ...)` or `dlsym(RTLD_NEXT, ...)` are also intercepted. \
Notice that `dlsym(<lib_handle>, ...)` returns an address that cannot be intercepted (profiled).

### 004 Assessment of overhead and error

Runs 1000 times a function which sleeps for 10000 us and returns the time spent. \
For every run collects the outer time, inner time (profiled time) and actual spent time. \
Returns the minimum, average, and maximum of the overhead and error.

```text
<------------------------- outer duration -------------------------->
                             <--------inner duration --------------->
                                          <---- actual duration ---->
                             <-- error -->
<------------- overhead ----------------->

error = inner duration - actual duration
overhead = outer duration - actual duration

inner duration is the profiled time
outer duration and actual duration is provided by the test setup.
```

### 005 Assessment of overhead and error for the 100th thread

Similar to [004](#004-assessment-of-overhead-and-error) but with the 100th thread allocated in the list.
It is expected a somewhat higher overhead and a similar error when compared with the results of [004](#004-assessment-of-overhead-and-error).

### 006 Single threaded

Similar to [001](#001-basic-interception-test) but with the single threaded variant.

### 007 Assessment of overhead and error for single thread

Similar to [004](#004-assessment-of-overhead-and-error) but with the single threaded variant. \
It is expected a much lower overhead and a similar error when compared with the results of [004](#004-assessment-of-overhead-and-error).
