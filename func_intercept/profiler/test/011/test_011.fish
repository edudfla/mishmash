#!/usr/bin/env fish
#-------------------------------------------------------------------------------
function check_data_consistency -a ts_i ts_f function_index f_i t_i t_f
    set -l error_mask 0
    test -z "$f_i"; and set error_mask (math $error_mask + 1)
    test -z "$t_i"; and set error_mask (math $error_mask + 2)
    test -z "$t_f"; and set error_mask (math $error_mask + 4)
    test "$f_i" -ne $function_index; and set error_mask (math $error_mask + 8)
    test "$t_i" -lt $ts_i; and set error_mask (math $error_mask + 16)
    test "$t_i" -gt $ts_f; and set error_mask (math $error_mask + 32)
    test "$t_f" -lt $ts_i; and set error_mask (math $error_mask + 64)
    test "$t_f" -gt $ts_f; and set error_mask (math $error_mask + 128)
    test "$t_f" -lt "$t_i"; and set error_mask (math $error_mask + 256)
    if test 0 -ne $error_mask
        echo FAIL - profiler data inconsistent: $function_index $error_mask
        return 1
    end
end
#-------------------------------------------------------------------------------
function check_data -a work_dir ts_i ts_f
    if test 0 -eq (count $work_dir/profiler-test_011_main-*-*-*.csv)
        echo -n FAIL - profiler data file missing
        return 1
    end
    set -l data_file (ls -1 -t $work_dir/profiler-test_011_main-*-*-*.csv)
    if test 2 -ne (cat $data_file[1] | wc -l)
        echo -n FAIL - profiler data does not contain only one line
        return 1
    end
    set -l a (cat $data_file[1] | string split ',')
    if test 6 -ne (count $a)
        echo -n FAIL - profiler data line does not contain three items
        return 1
    end
    set -l result 0
    check_data_consistency $ts_i $ts_f 1 $a[1..3]
    set result (math bitand $result, $status)
    check_data_consistency $ts_i $ts_f 2 $a[4..6]
    set result (math bitand $result, $status)
    if test 0 -ne $result
        echo FAIL - profiler data inconsistent: $error_mask
        return 1
    end
    echo PASS - data consistency
end
#-------------------------------------------------------------------------------
function main -a work_dir
    set -l test_dir (readlink -f (status dirname))
    set -l source_dir (path dirname $test_dir | path dirname)/source
    if not test -n "$work_dir" -a -d "$work_dir" -a -w "$work_dir"
        set work_dir (mktemp --directory --tmpdir)
        trap "rm -f -r $work_dir" EXIT INT QUIT TERM
    end
    set -l profiler_cflags -O0 # -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer
    #
    # The template version fails with optimization.
    # Even when the `LD_PRELOAD` is not set (the profiler is absent).
    # Why?
    #
    set -l global_cflags -O0 # -f-omit-frame-pointer -m-omit-leaf-frame-pointer
    gcc $global_cflags $profiler_cflags $test_dir/test_011_profiler.c -static -I$source_dir -c -o $work_dir/test_011_profiler.o
        or return 1
    ar rcs $work_dir/test_011_profiler.a $work_dir/test_011_profiler.o
        or return 1
    set -l PROFILER_DATA_DIR $work_dir
    set -l PROFILER_FLUSH_EVERY_RECORD 0
    set -l PROFILE_LIST_INCREASE 10
    gcc $global_cflags $profiler_cflags \
        $source_dir/profiler.c \
        $work_dir/test_011_profiler.a \
        -fPIC -shared -I$source_dir \
        -o $work_dir/libprofiler.so \
        -DPROFILER_DATA_DIR=$PROFILER_DATA_DIR \
        -DPROFILER_FLUSH_EVERY_RECORD=$PROFILER_FLUSH_EVERY_RECORD \
        -DPROFILE_LIST_INCREASE=$PROFILE_LIST_INCREASE
        or return 1
    g++ $global_cflags $test_dir/test_011_lib.cpp -fPIC -shared -o $work_dir/libtest_011_lib.so
        or return 1
    g++ $global_cflags $test_dir/test_011_main.cpp -ltest_011_lib -L$work_dir -I$test_dir -o $work_dir/test_011_main
        or return 1
    set -l gdb_output $work_dir/gdb_output.txt
    set -l ts_i (date +%s%N)
    begin
        set -lx LD_LIBRARY_PATH "$work_dir:$LD_LIBRARY_PATH"
        set -lx LD_PRELOAD $work_dir/libprofiler.so
        # rm -f -v $work_dir/libprofiler.so
        $work_dir/test_011_main
    end
    set -l ts_f (date +%s%N)
    check_data $work_dir $ts_i $ts_f
end
#-------------------------------------------------------------------------------
main $argv
#-------------------------------------------------------------------------------

