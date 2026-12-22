#!/usr/bin/env fish
#-------------------------------------------------------------------------------
function main
    argparse \
        'PROFILER_DATA_DIR=' \
        'PROFILER_FLUSH_EVERY_RECORD=' \
        'PROFILE_LIST_INCREASE=' \
        'DEBUG_MT_ISSUES=' \
        'call_count=' \
        'sleep_time_usec=' \
        'thread_count=' -- $argv

    set -l PROFILER_DATA_DIR $_flag_PROFILER_DATA_DIR
    set -l PROFILER_FLUSH_EVERY_RECORD $_flag_PROFILER_FLUSH_EVERY_RECORD
    set -l PROFILE_LIST_INCREASE $_flag_PROFILE_LIST_INCREASE
    set -l DEBUG_MT_ISSUES $_flag_DEBUG_MT_ISSUES
    set -l call_count $_flag_call_count
    set -l sleep_time_usec $_flag_sleep_time_usec
    set -l thread_count $_flag_thread_count

    set -l work_dir $PROFILER_DATA_DIR
    if not test -n "$work_dir" -a -d "$work_dir" -a -w "$work_dir"
        set work_dir (mktemp --directory --tmpdir)
        trap "rm -f -r $work_dir" EXIT INT QUIT TERM
        set PROFILER_DATA_DIR $work_dir
    end

    test -z "$PROFILER_FLUSH_EVERY_RECORD"; and set PROFILER_FLUSH_EVERY_RECORD 1
    test -z "$PROFILE_LIST_INCREASE"; and set PROFILE_LIST_INCREASE 5
    test -z "$DEBUG_MT_ISSUES"; and set DEBUG_MT_ISSUES 0
    test -z "$call_count"; and set call_count 10
    test -z "$sleep_time_usec"; and set sleep_time_usec 10000
    test -z "$thread_count"; and set thread_count 10

    set -l test_dir (readlink -f (status dirname))
    set -l source_dir (path dirname $test_dir | path dirname)/source
    set -l profiler_cflags -ggdb -O0 # -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer
    set -l global_cflags -ggdb -O0 # -f-omit-frame-pointer -m-omit-leaf-frame-pointer
    gcc $global_cflags $profiler_cflags $test_dir/test_012_profiler.c -static -I$source_dir -c -o $work_dir/test_012_profiler.o
        or return 1
    ar rcs $work_dir/test_012_profiler.a $work_dir/test_012_profiler.o
        or return 1
    gcc \
        $global_cflags \
        $profiler_cflags \
        $source_dir/profiler.c \
        $work_dir/test_012_profiler.a \
        -fPIC -shared \
        -I$source_dir \
        -o $work_dir/libprofiler.so \
        -DPROFILER_DATA_DIR=$PROFILER_DATA_DIR \
        -DPROFILER_FLUSH_EVERY_RECORD=$PROFILER_FLUSH_EVERY_RECORD \
        -DPROFILE_LIST_INCREASE=$PROFILE_LIST_INCREASE \
        -DDEBUG_MT_ISSUES=$DEBUG_MT_ISSUES
        or return 1
    gcc $global_cflags $test_dir/test_012_lib.c -fPIC -shared -o $work_dir/libtest_012_lib.so
        or return 1
    gcc $global_cflags $test_dir/test_012_main.c -ltest_012_lib -L$work_dir -I$test_dir -o $work_dir/test_012_main
        or return 1
    set -l data_dir $work_dir
    begin
        set -lx LD_LIBRARY_PATH "$work_dir:$LD_LIBRARY_PATH"
        set -lx LD_PRELOAD $work_dir/libprofiler.so
        # $work_dir/test_012_main 100 10000 100
        # return 1
        # gdb --command=(echo -e "set breakpoint pending on\nset disassemble-next-line on\nbreak test_012_main.c:108\nrun" | psub) --args $work_dir/test_012_main
        # return 1
        # gdb --command=(echo -e "run" | psub) --args $work_dir/test_012_main $call_count $sleep_time_usec $thread_count $data_dir
        # return 1
        $work_dir/test_012_main $call_count $sleep_time_usec $thread_count $data_dir
    end
    #
    # test_012_main_output = $data_dir/thread-*-*-*.csv
    #
    set -l whole_data $work_dir/whole_data.csv
    # set -l profilers $work_dir/profiler-test_012_main-*-*-*.csv
    set -l threads $work_dir/thread-test_012_main-*-*-*.csv
    # if test (count $profilers) -ne (count $threads)
    #     echo FAIL - number of profiler and thread data files does not match >& 2
    #     return 1
    # end

    for i in (seq (count $threads))
        set -l t (path basename $threads[$i])
        set -l t_d (string sub -s 8 -e -11 $t)
        if test 1 -ne (count $work_dir/profiler-$t_d-*.csv)
            echo WARN - no matching profiler data for $t >& 2
            continue
        end
        set -l profiler $work_dir/profiler-$t_d-*.csv
        set -l sz_a (cat $profiler | wc -c)
        if test 0 -eq $sz_a
            echo WARN - $profiler is empty >& 2
            continue
        end
        set -l sz_d (cat $threads[$i] | wc -l)
        set -l sz_b (cat $profiler | wc -l)
        if test (math $sz_b - 1) -ne $sz_d # accounts the initial warm up call
            echo "WARN - $profiler corrupted (number of lines: $sz_b - 1 != $sz_d)" >& 2
            continue
        end
        set -l sz_c (tail -n 1 $profiler | wc -c)
        if test $sz_c -ne (math $sz_a / $sz_b)
            echo WARN - $profiler corrupted \(last record\)>& 2
            continue
        end
        paste -d , $threads[$i] (tail -n +2 $profiler | psub) >> $whole_data
    end

    set -l a (sqlite3 ":memory:" \
        "create table t(a int, b int, c int, d int, e int, f int, g int);" \
        ".import --csv '$whole_data' t" \
        "create temp table a as select c - b as t_outer, g - f as t_inner, d as t_sleep from t;" \
        "create temp table b as select t_outer - t_sleep as overhead, t_inner - t_sleep as error from a;" \
        "select
            min(overhead),
            avg(overhead),
            max(overhead),
            min(error),
            avg(error),
            max(error),
            (select count(*) from a where t_outer < 0),
            (select count(*) from a where t_inner < 0),
            (select count(*) from b where overhead < 0),
            (select count(*) from b where error < 0) from b;" |
        string split '|')
    set -l error_mask 0
    test 0 -lt $a[7]
        and set error_mask (math $error_mask + 1)
    test 0 -lt $a[7]
        and set error_mask (math $error_mask + 2)
    test 0 -lt $a[7]
        and set error_mask (math $error_mask + 4)
    test 0 -lt $a[7]
        and set error_mask (math $error_mask + 8)
    test (math $call_count x $thread_count) -ne (cat $whole_data | wc -l)
        and set error_mask (math $error_mask + 16)
    if test 0 -ne $error_mask
        echo FAIL - data consistency error: $error_mask >& 2
        return 1
    end
    echo -n "settings:"
    echo -n " --PROFILER_FLUSH_EVERY_RECORD=$PROFILER_FLUSH_EVERY_RECORD"
    echo -n " --PROFILE_LIST_INCREASE=$PROFILE_LIST_INCREASE"
    echo -n " --DEBUG_MT_ISSUES=$DEBUG_MT_ISSUES"
    echo -n " --call_count=$call_count"
    echo -n " --sleep_time_usec=$sleep_time_usec"
    echo -n " --thread_count=$thread_count"
    echo
    echo "num records: "(math $call_count x $thread_count) \($call_count calls, $thread_count threads\)
    echo "min overhead (ns): $a[1]"
    echo "avg overhead (ns): $a[2]"
    echo "max overhead (ns): $a[3]"
    echo "min error (ns): $a[4]"
    echo "avg error (ns): $a[5]"
    echo "max error (ns): $a[6]"
end
#-------------------------------------------------------------------------------
main $argv
#-------------------------------------------------------------------------------

