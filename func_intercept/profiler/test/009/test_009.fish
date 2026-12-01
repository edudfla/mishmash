#!/usr/bin/env fish
#-------------------------------------------------------------------------------
function main -a work_dir
    set -l test_dir (readlink -f (status dirname))
    set -l source_dir (path dirname $test_dir | path dirname)/source
    if not test -n "$work_dir" -a -d "$work_dir" -a -w "$work_dir"
        set work_dir (mktemp --directory --tmpdir)
        trap "rm -f -r $work_dir" EXIT INT QUIT TERM
    end
    set -l profiler_cflags -ggdb -O0 # -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer
    set -l global_cflags -ggdb -O0 # -f-omit-frame-pointer -m-omit-leaf-frame-pointer
    gcc $global_cflags $profiler_cflags $test_dir/test_009_profiler.c -static -I$source_dir -c -o $work_dir/test_009_profiler.o
        or return 1
    ar rcs $work_dir/test_009_profiler.a $work_dir/test_009_profiler.o
        or return 1
    set -l PROFILER_DATA_DIR $work_dir
    set -l PROFILER_FLUSH_EVERY_RECORD 0
    set -l PROFILE_LIST_INCREASE 0
    gcc $global_cflags $profiler_cflags $source_dir/profiler.c $work_dir/test_009_profiler.a -fPIC -shared -I$source_dir -o $work_dir/libprofiler.so -DPROFILER_DATA_DIR=$PROFILER_DATA_DIR -DPROFILER_FLUSH_EVERY_RECORD=$PROFILER_FLUSH_EVERY_RECORD -DPROFILE_LIST_INCREASE=$PROFILE_LIST_INCREASE
        or return 1
    gcc $global_cflags $test_dir/test_009_lib.c -fPIC -shared -o $work_dir/libtest_009_lib.so
        or return 1
    gcc $global_cflags $test_dir/test_009_main.c -ltest_009_lib -L$work_dir -I$test_dir -o $work_dir/test_009_main
        or return 1
    set -l ts_i (date +%s%N)
    begin
        set -lx LD_LIBRARY_PATH "$work_dir:$LD_LIBRARY_PATH"
        set -lx LD_PRELOAD $work_dir/libprofiler.so
        # gdb --command=(echo -e "set breakpoint pending on\nbreak test_009_main.c:12\nrun" | psub) --args $work_dir/test_009_main
        # return 1
        $work_dir/test_009_main
    end
    set -l ts_f (date +%s%N)
    if test 0 -eq (count $work_dir/profiler-test_009_main-*-*-*.csv)
        echo FAIL - profiler data not generated.
        return 1
    end
    set -l profiler_data (ls -1 -t $work_dir/profiler-test_009_main-*-*-*.csv)[1]
    if test 1 -ne (cat $profiler_data | wc -l)
        echo FAIL - profiler data does not have only one line.
        return 1
    end
    cat $profiler_data | read -d , -a a
    if test 3 -ne (count $a)
        echo FAIL - profiler data does not have three elements.
        return 1
    end
    set fail_mask 0
    test -z "$a[1]"; and set fail_mask (math $fail_mask + 1)
    test -z "$a[2]"; and set fail_mask (math $fail_mask + 2)
    test -z "$a[3]"; and set fail_mask (math $fail_mask + 4)
    test 1 -ne "$a[1]"; and set fail_mask (math $fail_mask + 8)
    test $ts_i -gt "$a[2]"; and set fail_mask (math $fail_mask + 16)
    test $ts_f -lt "$a[3]"; and set fail_mask (math $fail_mask + 32)
    if test 0 -ne $fail_mask
        echo FAIL - profiler content is not consistent: $fail_mask
        return 1
    end
    echo PASS - Single treaded profiler in multithreaded application.
end
#-------------------------------------------------------------------------------
main $argv
#-------------------------------------------------------------------------------

