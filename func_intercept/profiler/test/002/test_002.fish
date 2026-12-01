#!/usr/bin/env fish
#-------------------------------------------------------------------------------
function check_registers -a gdb_output line_begin_before line_end_before line_begin_after line_end_after description
    #
    # Expected diffs are only for rbp, rip, and rsp.
    #
    set -l registers_diff (comm -3 \
        (sed -n -e (math $line_begin_before + 1),(math $line_end_before - 1)p $gdb_output | sort | psub) \
        (sed -n -e (math $line_begin_after + 1),(math $line_end_after - 1)p $gdb_output | sort | psub))
    set -l registers_in_diff (printf '%s\n' $registers_diff | while read -t -a a; echo $a[1]; end | sort | uniq)
    set -l ignored_registers_count 0
    for ignored_register in rbp rip rsp
        contains $ignored_register $registers_in_diff
            and set ignored_registers_count (math $ignored_registers_count + 1)
    end
    test $ignored_registers_count -eq (math (count $registers_diff) / 2)
    set -l result $status
    test 0 -eq $result
        and echo -n PASS
        or echo -n FAIL
    echo " - $description"
    test 0 -ne $result
        and printf '%s\n' $registers_diff >& 2
    return $result
end
#-------------------------------------------------------------------------------
function check_stack -a gdb_output line_begin_before line_end_before line_begin_after line_end_after description
    #
    # Expected no diffs.
    # Mind that the stack inside the intercepted function is dumped with
    # the offset of the return address already taken into account.
    #
    set -l stack_diff (comm -3 \
        (sed -n -e (math $line_begin_before + 1),(math $line_end_before - 1)p $gdb_output | sort | psub) \
        (sed -n -e (math $line_begin_after + 1),(math $line_end_after - 1)p $gdb_output | sort | psub))
    test 0 -eq (count $stack_diff)
        and echo -n PASS
        or echo -n FAIL
    echo " - $description"
    test 0 -ne (count $stack_diff)
        and printf '%s\n' $stack_diff
end
#-------------------------------------------------------------------------------
function check_data -a work_dir ts_i ts_f
    if test 0 -eq (count $work_dir/profiler-test_002_main-*-*-*.csv)
        echo -n FAIL - profiler data file missing
        return 1
    end
    set -l data_file (ls -1 -t $work_dir/profiler-test_002_main-*-*-*.csv)
    if test 1 -ne (cat $data_file[1] | wc -l)
        echo -n FAIL - profiler data does not contain only one line
        return 1
    end
    set -l a (cat $data_file[1] | string split ',')
    if test 3 -ne (count $a)
        echo -n FAIL - profiler data line does not contain three items
        return 1
    end
    set -l error_mask 0
    test -z "$a[1]"; and set error_mask (math $error_mask + 1)
    test -z "$a[2]"; and set error_mask (math $error_mask + 2)
    test -z "$a[3]"; and set error_mask (math $error_mask + 4)
    test "$a[1]" -ne 2; and set error_mask (math $error_mask + 8)
    test "$a[2]" -lt $ts_i; and set error_mask (math $error_mask + 16)
    test "$a[2]" -gt $ts_f; and set error_mask (math $error_mask + 32)
    test "$a[3]" -lt $ts_i; and set error_mask (math $error_mask + 64)
    test "$a[3]" -gt $ts_f; and set error_mask (math $error_mask + 128)
    test "$a[3]" -lt "$a[2]"; and set error_mask (math $error_mask + 256)
    if test 0 -ne $error_mask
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
    # set -l global_cflags -ggdb -O0
    #
    # There is not need for debug info with DTRACE_PROBE.
    # For this test to work properly all artifacts *MUST* be compiled
    # *WITHOUT* optimization.
    # When the optimization level is anything above zero the frame pointer is
    # omitted.
    # When the optimization level is anything above zero the frame pointer
    # compiler options are not taken into account.
    # The profiler requires the frame pointer.
    # The test of the dump of the stack to needs to be aware of the
    # presence or absence of stack frame in the library that contains the
    # profiled function.
    #
    set -l profiler_cflags -O0 # -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer
    set -l global_cflags -O0 # -f-omit-frame-pointer -m-omit-leaf-frame-pointer
    gcc $global_cflags $profiler_cflags $test_dir/test_002_profiler.c -static -I$source_dir -c -o $work_dir/test_002_profiler.o
        or return 1
    ar rcs $work_dir/test_002_profiler.a $work_dir/test_002_profiler.o
        or return 1
    set -l PROFILER_DATA_DIR $work_dir
    set -l PROFILER_FLUSH_EVERY_RECORD 0
    set -l PROFILE_LIST_INCREASE 10
    gcc $global_cflags $profiler_cflags $source_dir/profiler.c $work_dir/test_002_profiler.a -fPIC -shared -I$source_dir -o $work_dir/libprofiler.so -DPROFILER_DATA_DIR=$PROFILER_DATA_DIR -DPROFILER_FLUSH_EVERY_RECORD=$PROFILER_FLUSH_EVERY_RECORD -DPROFILE_LIST_INCREASE=$PROFILE_LIST_INCREASE
        or return 1
    gcc $global_cflags $test_dir/test_002_lib.c -fPIC -shared -o $work_dir/libtest_002_lib.so
        or return 1
    gcc $global_cflags $test_dir/test_002_main.c -ltest_002_lib -L$work_dir -I$test_dir -o $work_dir/test_002_main
        or return 1
    set -l ts_i (date +%s%N)
    set -l gdb_output $work_dir/gdb_output.txt
    begin
        set -lx LD_LIBRARY_PATH "$work_dir:$LD_LIBRARY_PATH"
        set -lx LD_PRELOAD $work_dir/libprofiler.so
        # gdb --args $work_dir/test_002_main
        # return 1
        # gdb --command=$test_dir/test_002.gdb --batch-silent --args $work_dir/test_002_main
        #
        # There is something with the parity flag in the reentrant call.
        # The test is unstable because of that.
        # Maybe it has to do with optimization.
        #
        # gdb --command=(echo -e "set breakpoint pending on\nset disassemble-next-line on\nbreak test_002_main.c:12\nbreak profiler.c:335" | psub) --args $work_dir/test_002_main
        # return 1
        gdb --command=$test_dir/test_002.gdb --batch --args $work_dir/test_002_main 2>/dev/null > $gdb_output
    end
    set -l ts_f (date +%s%N)
    set -l test_002_probe_ (rg -I -n -o -r '' --field-match-separator= -e '(?-u)^test_002_probe_' $gdb_output)
    #echo "test_002_probe_["(count $test_002_probe_)"] = $test_002_probe_"
    if test 20 -ne (count $test_002_probe_)
        echo "FAIL - nested function call to test_002_function_inline missing"
    else
        echo "PASS - nested function call invoked"

        check_registers $gdb_output $test_002_probe_[1]  $test_002_probe_[2]  $test_002_probe_[5]  $test_002_probe_[6]  "registers on entry"
        check_stack     $gdb_output $test_002_probe_[3]  $test_002_probe_[4]  $test_002_probe_[7]  $test_002_probe_[8]  "stack on entry"

        #check_registers $gdb_output $test_002_probe_[5]  $test_002_probe_[6]  $test_002_probe_[9]  $test_002_probe_[10]  "registers on reentrant call"
        #check_stack     $gdb_output $test_002_probe_[7]  $test_002_probe_[8]  $test_002_probe_[11] $test_002_probe_[12]  "stack on reentrant call"

        check_registers $gdb_output $test_002_probe_[13] $test_002_probe_[14] $test_002_probe_[17] $test_002_probe_[18] "registers on exit"
        check_stack     $gdb_output $test_002_probe_[15] $test_002_probe_[16] $test_002_probe_[19] $test_002_probe_[20] "stack on exit"

        check_data      $work_dir   $ts_i $ts_f
    end
end
#-------------------------------------------------------------------------------
main $argv
#-------------------------------------------------------------------------------

