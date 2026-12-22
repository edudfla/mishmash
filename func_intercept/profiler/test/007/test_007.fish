#!/usr/bin/env fish
#-------------------------------------------------------------------------------
function main -a work_dir
    argparse \
        'PROFILER_DATA_DIR=' \
        'PROFILER_FLUSH_EVERY_RECORD=' \
        'PROFILE_LIST_INCREASE=' \
        'DEBUG_MT_ISSUES=' \
        'call_count=' \
        'sleep_time_usec=' \
        -- $argv

    set -l PROFILER_DATA_DIR $_flag_PROFILER_DATA_DIR
    set -l PROFILER_FLUSH_EVERY_RECORD $_flag_PROFILER_FLUSH_EVERY_RECORD
    set -l PROFILE_LIST_INCREASE $_flag_PROFILE_LIST_INCREASE
    set -l call_count $_flag_call_count
    set -l sleep_time_usec $_flag_sleep_time_usec

    set -l work_dir $PROFILER_DATA_DIR
    if not test -n "$work_dir" -a -d "$work_dir" -a -w "$work_dir"
        set work_dir (mktemp --directory --tmpdir)
        trap "rm -f -r $work_dir" EXIT INT QUIT TERM
        set PROFILER_DATA_DIR $work_dir
    end

    test -z "$PROFILER_FLUSH_EVERY_RECORD"; and set PROFILER_FLUSH_EVERY_RECORD 0
    test -z "$PROFILE_LIST_INCREASE"; and set PROFILE_LIST_INCREASE 0
    test -z "$call_count"; and set call_count 10
    test -z "$sleep_time_usec"; and set sleep_time_usec 10000

    set -l test_dir (readlink -f (status dirname))
    set -l source_dir (path dirname $test_dir | path dirname)/source
    if not test -n "$work_dir" -a -d "$work_dir" -a -w "$work_dir"
        set work_dir (mktemp --directory --tmpdir)
        trap "rm -f -r $work_dir" EXIT INT QUIT TERM
    end

    set -l profiler_cflags -O0 # -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer
    set -l global_cflags -O # -f-omit-frame-pointer -m-omit-leaf-frame-pointer
    gcc $global_cflags $profiler_cflags $test_dir/test_007_profiler.c -static -I$source_dir -c -o $work_dir/test_007_profiler.o
        or return 1
    ar rcs $work_dir/test_007_profiler.a $work_dir/test_007_profiler.o
        or return 1
    gcc \
        $global_cflags \
        $profiler_cflags \
        $source_dir/profiler.c \
        $work_dir/test_007_profiler.a \
        -fPIC -shared \
        -I$source_dir \
        -o $work_dir/libprofiler.so \
        -DPROFILER_DATA_DIR=$PROFILER_DATA_DIR \
        -DPROFILER_FLUSH_EVERY_RECORD=$PROFILER_FLUSH_EVERY_RECORD \
        -DPROFILE_LIST_INCREASE=$PROFILE_LIST_INCREASE
        or return 1
    gcc $global_cflags $test_dir/test_007_lib.c -fPIC -shared -o $work_dir/libtest_007_lib.so
        or return 1
    gcc $global_cflags $test_dir/test_007_main.c -ltest_007_lib -L$work_dir -I$test_dir -o $work_dir/test_007_main
        or return 1
    set -lx test_007_main_output $work_dir/test_007_main_output.txt
    set -l call_count 1000
    begin
        set -lx LD_LIBRARY_PATH "$work_dir:$LD_LIBRARY_PATH"
        set -lx LD_PRELOAD $work_dir/libprofiler.so
        $work_dir/test_007_main $call_count $sleep_time_usec > $test_007_main_output
    end
    set -l whole_data $work_dir/whole_data.csv
    paste -d , $test_007_main_output (ls -1 -t $work_dir/profiler-test_007_main-*-*-*.csv)[1] > $whole_data
    set -l a (sqlite3 ":memory:" \
        "create table t(a int, b int, c int, d int, e int, f int, g int);" \
        ".import --csv '$whole_data' t" \
        "with
            a as (select c - b as t_outer, g - f as t_inner, d as t_sleep from t),
            b as (select t_outer - t_sleep as overhead, t_inner - t_sleep as error from a)
        select min(overhead), avg(overhead), max(overhead), min(error), avg(error), max(error) from b;" |
        string split '|')
    echo -n "settings:"
    echo -n " --PROFILER_FLUSH_EVERY_RECORD=$PROFILER_FLUSH_EVERY_RECORD"
    echo -n " --PROFILE_LIST_INCREASE=$PROFILE_LIST_INCREASE"
    echo -n " --call_count=$call_count"
    echo -n " --sleep_time_usec=$sleep_time_usec"
    echo
    echo "num records: $call_count"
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

