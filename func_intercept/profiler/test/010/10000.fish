#!/usr/bin/env fish
set -l overall_calls 10000
#
# Actual single threaded (without multithread support profiler).
#
set -l d (date -In); and echo $d (date +%s%N -d $d)
./test_010.fish \
    --PROFILER_FLUSH_EVERY_RECORD=0 \
    --PROFILE_LIST_INCREASE=0 \
    --thread_count=1 \
    --call_count=$overall_calls
#
# Only one thread with multithread support profiler.
#
# set -l d (date -In); and echo $d (date +%s%N -d $d)
# ./test_010.fish \
#     --PROFILER_FLUSH_EVERY_RECORD=0 \
#     --PROFILE_LIST_INCREASE=1 \
#     --thread_count=1 \
#     --call_count=$overall_calls
#
# One to 100 threads, one thread per chunk.
#
for t_c in (seq 100)
    set -l d (date -In); and echo $d (date +%s%N -d $d)
    ./test_010.fish \
        --PROFILER_FLUSH_EVERY_RECORD=0 \
        --PROFILE_LIST_INCREASE=1 \
        --thread_count=$t_c \
        --call_count=(math ceil\($overall_calls / $t_c\))
end
set -l d (date -In); and echo $d (date +%s%N -d $d)
#
# 100 threads, 100 threads per chunk.
#
./test_010.fish \
    --PROFILER_FLUSH_EVERY_RECORD=0 \
    --PROFILE_LIST_INCREASE=100 \
    --thread_count=100 \
    --call_count=100
set -l d (date -In); and echo $d (date +%s%N -d $d)
