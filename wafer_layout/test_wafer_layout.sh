#!/usr/bin/env fish
#-------------------------------------------------------------------------------
function test_wafer_layout -a wafer_radius die_width die_height use_method
    math $wafer_radius >/dev/null
        or set wafer_radius 150
    math $die_width >/dev/null
        or set die_width 30
    math $die_height >/dev/null
        or set die_height 30
    math $use_method >/dev/null
        or set use_method 3
    set -l r $wafer_radius
    set -l w $die_width
    set -l h $die_height
    set -l m $use_method
    set -l f (mktemp)
    trap "rm -f $f" EXIT INT QUIT TERM
    ./wafer_layout.py -r $r -w $w -e $h -m $m > $f
    set -l c_1 (cat $f | wc -l)
    set -l c_2 (sort -k1n,1 -k2n,2 $f | uniq | wc -l)
    if test $c_1 -ne $c_2
        echo "FAIL - $c_1 != $c_2" >& 2
    else
        echo "PASS - $c_1 dies" >& 2
        set -l wr5 (math $wafer_radius + 5)
        gnuplot -p (echo "
            set xrange [-$wr5:$wr5]
            set yrange [-$wr5:$wr5]
            set zeroaxis linecolor rgb 'white'
            set terminal qt size 900,900
            plot \
                '$f' using 1:2:3:4 with vectors, \
                '' using (0):(0):($wafer_radius) with circles" | psub) 
    end
end
#-------------------------------------------------------------------------------
test_wafer_layout $argv
#-------------------------------------------------------------------------------
