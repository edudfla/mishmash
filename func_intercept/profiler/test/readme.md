### 000 Pre requisites
1. [gdb](https://www.sourceware.org/gdb/)
2. [gcc](https://gcc.gnu.org/)
3. [ripgrep](https://ripgrep.dev/)
4. [fish shell](https://fishshell.com/)
5. [sqlite](https://sqlite.org/)
6. [SystemTap](https://sourceware.org/systemtap/wiki/AddingUserSpaceProbingToApps)

### 001 Basic interception test

[source](001) \
Intercepts a function and verifies that the registers and stack is preserved by the prologue and epilogue.

### 002 Basic interception test reentrant

[source](002) \
Basic test reentrant.
Intercepts a function that calls another intercepted function and verifies that the registers and stack is preserved by the prologue and epilogue. \
Only the first intercepted call shall be profiled.

### 003 Basic interception test dynamically loaded function

[source](003) \
Ensures that functions loaded using `<lib handle> = dlopen()` and `dlsym(RTLD_DEFAULT, ...)` or `dlsym(RTLD_NEXT, ...)` are also intercepted. \
Notice that `dlsym(<lib_handle>, ...)` returns an address that cannot be intercepted (profiled).

### 004 Assessment of overhead and error

[source](004) \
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

[source](005) \
Similar to [004](#004-assessment-of-overhead-and-error) but with the 100th thread allocated in the list.
It is expected a somewhat higher overhead and a similar error when compared with the results of [004](#004-assessment-of-overhead-and-error).

### 006 Single threaded

[source](006) \
Similar to [001](#001-basic-interception-test) but with the single threaded variant.

### 007 Assessment of overhead and error for single thread

[source](007) \
Similar to [004](#004-assessment-of-overhead-and-error) but with the single threaded variant. \
It is expected a much lower overhead and a similar error when compared with the results of [004](#004-assessment-of-overhead-and-error).

### 008 Reuse of thread slot

[source](008) \
Runs 100 threads each one with one profiled request. \
Then run a 101st thread and assess the performance. \
The performance of this test shall be better than test [005](#005-assessment-of-overhead-and-error-for-the-100th-thread).

### 009 Single threaded profiler in multithreaded application

[source](009) \
Ensures that when the profiled functions are always called from only one of the threads of a multithread application the single threaded profiler can be used. \
This test surfaced a bug in the single threaded version of the profiler. \
The profiler data file has to be opened in the context of the thread that calls the profiled functions. \
If the profiler data file is opened in another thread, a SIGSEGV is thrown.

### 010 Test data consistency in multithread application

[source](010) \
Compiles with multithread support and now flushing at every profile record. \
Runs 12 threads, each thread 1000 samples, each sample 10000 microseconds sleep. \
Collects all data and calculates the overall error and overhead. \
Perform basic checks over that profiler and thread data:
* Number of lines of profiler data matches the number of lines of thread data.
* Last record of profiler data is not corrupt.

It was seen that the test setup is somewhat unstable with regard to the number of threads. \
It was confirmed that when there is a flush for every profile record the performance is noticeably hit. \
It was seen that sleeping in the application at certain points seems to affect the instability when the number of threads is increased, but it is still quite unstable.
It was seen that the average error is around 1000 nanoseconds +6%/-3% in the system it was tested. \
It was seen that there is some spot where all threads fail by returning an empty profiler data. In these cases the application returns immediately. It is not clear why this happens but it may well be that it happens because the application design lacks robustness.

### 011 Testing with C++ functions

[source](011) \
Asserts that the profiler works as expected for C++ functions. \
Test with pure virtual function template class function. \
The test with template class function fails when optimization enabled, even without the profiler. This needs further investigation.
