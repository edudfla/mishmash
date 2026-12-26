#!/usr/bin/env -S python3 -u

import argparse
import math
import sys
from collections import Counter

class wafer_layout(object):

    #
    # Method 1.
    # The "no premature optimization" method.
    # For every die checks if all the four corners are inside the wafer
    # comparing the square of the distance of the farthest corner to the
    # center of the wafer and the square of the wafer radius.
    # In a sense it is not the optimization baseline because already avoids
    # a costly square root operation.
    #
    def _is_inside_wafer(self, wafer_radius_squared, die_width, die_height, x_left, y_bottom):
        if x_left > 0:
            if y_bottom > 0:
                return (x_left + die_width) ** 2 + (y_bottom + die_height) ** 2 <= wafer_radius_squared
            else:
                return (x_left + die_width) ** 2 + y_bottom ** 2 <= wafer_radius_squared
        else:
            if y_bottom > 0:
                return x_left ** 2 + (y_bottom + die_height) ** 2 <= wafer_radius_squared
            else:
                return x_left ** 2 + y_bottom ** 2 <= wafer_radius_squared

    def _layout_rows(self, wafer_radius_squared, die_width, die_height, x_left_center, y_bottom):
        number_of_dies_in_row = 0
        x_left = x_left_center
        while self._is_inside_wafer(wafer_radius_squared, die_width, die_height, x_left, y_bottom):
            print(f"{x_left} {y_bottom} {die_width} {die_height}")
            number_of_dies_in_row += 1
            x_left -= die_width
        x_left = x_left_center + die_width
        while self._is_inside_wafer(wafer_radius_squared, die_width, die_height, x_left, y_bottom):
            number_of_dies_in_row += 1
            print(f"{x_left} {y_bottom} {die_width} {die_height}")
            x_left += die_width
        return number_of_dies_in_row

    def _layout_columns(self, wafer_radius, die_width, die_height):
        wafer_radius_squared = wafer_radius * wafer_radius
        y_bottom = -die_height / 2
        x_left_center = -die_width / 2
        while 0 < self._layout_rows(wafer_radius_squared, die_width, die_height, x_left_center, y_bottom):
            y_bottom -= die_height
        y_bottom = die_height / 2
        while 0 < self._layout_rows(wafer_radius_squared, die_width, die_height, x_left_center, y_bottom):
            y_bottom += die_height

    #
    # Method 2.
    # An optimization of the method 1 by segregating first in halves and then
    # in quadrants and additionally uses an optimized accumulation of the
    # square of the radius ((a + b)^2 = a^2 + 2*a*b + b^2).
    #
    def _layout_rows_lower_left_quadrant(self, wafer_radius, die_width, die_height, x, y):
        x_max_2 = wafer_radius * wafer_radius - y * y
        x_2 = x * x
        die_width_2 = die_width * die_width
        while x_2 <= x_max_2:
            print(f"{-x} {-y} {die_width} {die_height}")
            x_2 += 2 * x * die_width + die_width_2
            x += die_width

    def _layout_rows_lower_right_quadrant(self, wafer_radius, die_width, die_height, x, y):
        x_max_2 = wafer_radius * wafer_radius - y * y
        x_2 = x * x
        die_width_2 = die_width * die_width
        x_2 += 2 * x * die_width + die_width_2
        while x_2 <= x_max_2:
            print(f"{x} {-y} {die_width} {die_height}")
            x += die_width
            x_2 += 2 * x * die_width + die_width_2

    def _layout_rows_upper_left_quadrant(self, wafer_radius, die_width, die_height, x, y):
        x_max_2 = wafer_radius * wafer_radius - y * y
        y -= die_height
        x_2 = x * x
        die_width_2 = die_width * die_width
        while x_2 <= x_max_2:
            print(f"{-x} {y} {die_width} {die_height}")
            x_2 += 2 * x * die_width + die_width_2
            x += die_width

    def _layout_rows_upper_right_quadrant(self, wafer_radius, die_width, die_height, x, y):
        x_max_2 = wafer_radius * wafer_radius - y * y
        y -= die_height
        x_2 = x * x
        die_width_2 = die_width * die_width
        x_2 += 2 * x * die_width + die_width_2
        while x_2 <= x_max_2:
            print(f"{x} {y} {die_width} {die_height}")
            x += die_width
            x_2 += 2 * x * die_width + die_width_2

    def _layout_columns_lower_half(self, wafer_radius, die_width, die_height, x, y):
        while y < wafer_radius:
            self._layout_rows_lower_left_quadrant(wafer_radius, die_width, die_height, x, y)
            self._layout_rows_lower_right_quadrant(wafer_radius, die_width, die_height, x, y)
            y += die_height

    def _layout_columns_upper_half(self, wafer_radius, die_width, die_height, x, y):
        y += die_height
        while y < wafer_radius:
            self._layout_rows_upper_left_quadrant(wafer_radius, die_width, die_height, x, y)
            self._layout_rows_upper_right_quadrant(wafer_radius, die_width, die_height, x, y)
            y += die_height

    def _layout_columns_halves(self, wafer_radius, die_width, die_height):
        self._layout_columns_lower_half(wafer_radius, die_width, die_height, die_width / 2, die_height / 2)
        self._layout_columns_upper_half(wafer_radius, die_width, die_height, die_width / 2, die_height / 2)

    #
    # Optimization over method 2 taking into account the symmetry which allows
    # mirroring. Only one quadrant actually needs to be calculated. The others
    # can be mirrored on x, on y, and on origin.
    # The choice of the lower left quadrant is convenient because the x and y
    # coordinates are for the lower left corner which makes the iteration and
    # comparison with the limits easier (no need to evaluate one step ahead).
    #
    def _layout_quarter_mirrored(self, wafer_radius, die_width, die_height, count_only=False):
        num_dies = 0
        y = die_height / 2
        while y <= wafer_radius:
            x = die_width / 2
            x_max_2 = wafer_radius * wafer_radius - y * y
            x_2 = x * x
            die_width_2 = die_width * die_width
            while x_2 <= x_max_2:
                if not count_only:
                    print(f"{-x} {-y} {die_width} {die_height}")
                num_dies += 1
                if x > die_width:
                    if not count_only:
                        print(f"{x - die_width} {-y} {die_width} {die_height}")
                    num_dies += 1
                if y > die_height:
                    if not count_only:
                        print(f"{-x} {y - die_height} {die_width} {die_height}")
                    num_dies += 1
                if x > die_width and y > die_height:
                    if not count_only:
                        print(f"{x - die_width} {y - die_height} {die_width} {die_height}")
                    num_dies += 1
                x_2 += 2 * x * die_width + die_width_2
                x += die_width
            y += die_height
        return num_dies

    #
    # The actual advantage of method 3 ("quarter mirrored") is that it made it
    # easier to extend for the central die centered only in x, or y, or no
    # central die (coordinate with x equals 0 and y equals 0 is a corner of
    # each of the four central dies).
    #
    def _layout_die_aligned(self, wafer_radius, die_width, die_height, x_0_off_dies, y_0_off_dies, count_only=False):
        num_dies = 0
        if x_0_off_dies:
            y = die_height
        else:
            y = die_height / 2
        while y <= wafer_radius:
            if y_0_off_dies:
                x = die_width
            else:
                x = die_width / 2
            x_max_2 = wafer_radius * wafer_radius - y * y
            x_2 = x * x
            die_width_2 = die_width * die_width
            while x_2 <= x_max_2:
                if not count_only:
                    print(f"{-x} {-y} {die_width} {die_height}")
                num_dies += 1
                if x >= die_width:
                    if not count_only:
                        print(f"{x - die_width} {-y} {die_width} {die_height}")
                    num_dies += 1
                if y >= die_height:
                    if not count_only:
                        print(f"{-x} {y - die_height} {die_width} {die_height}")
                    num_dies += 1
                if x >= die_width and y >= die_height:
                    if not count_only:
                        print(f"{x - die_width} {y - die_height} {die_width} {die_height}")
                    num_dies += 1
                x_2 += 2 * x * die_width + die_width_2
                x += die_width
            y += die_height
        return num_dies

    def _print_ne_se_sw_nw(self, x, y, die_width, die_height, ne_se_sw_nw_mask):
        if 0 == ne_se_sw_nw_mask: # NE
            print(f"{x} {y} {die_width} {die_height}")
        elif 1 == ne_se_sw_nw_mask: # SE
            print(f"{x} {y + die_height} {die_width} {-die_height}")
        elif 2 == ne_se_sw_nw_mask: # SW
            print(f"{x + die_width} {y + die_height} {-die_width} {-die_height}")
        elif 3 == ne_se_sw_nw_mask: # NW
            print(f"{x + die_width} {y} {-die_width} {die_height}")
        elif 4 == ne_se_sw_nw_mask: # N (convergent)
            if x >= 0:
                if y >= 0: # SW
                    print(f"{x + die_width} {y + die_height} {-die_width} {-die_height}")
                else: # NW
                    print(f"{x + die_width} {y} {-die_width} {die_height}")
            else:
                if y >= 0: # SE
                    print(f"{x} {y + die_height} {die_width} {-die_height}")
                else: # NE
                    print(f"{x} {y} {die_width} {die_height}")
        elif 5 == ne_se_sw_nw_mask: # S (divergent)
            if x >= 0:
                if y >= 0: # NE
                    print(f"{x} {y} {die_width} {die_height}")
                else: # SE
                    print(f"{x} {y + die_height} {die_width} {-die_height}")
            else:
                if y >= 0: # NW
                    print(f"{x + die_width} {y} {-die_width} {die_height}")
                else: # SW
                    print(f"{x + die_width} {y + die_height} {-die_width} {-die_height}")

    def _layout_arrows(self, wafer_radius, die_width, die_height, bit_mask):
        x_0_off_dies = 0 != 0b00001 & bit_mask
        y_0_off_dies = 0 != 0b00010 & bit_mask
        ne_se_sw_nw_mask = (0b11100 & bit_mask) >> 2
        if y_0_off_dies:
            y = die_height
        else:
            y = die_height / 2
        while y <= wafer_radius:
            if x_0_off_dies:
                x = die_width
            else:
                x = die_width / 2
            x_max_2 = wafer_radius * wafer_radius - y * y
            x_2 = x * x
            die_width_2 = die_width * die_width
            while x_2 <= x_max_2:
                # bits 3 to 5:
                # 0 -> NE
                # 1 -> SE
                # 2 -> SW
                # 3 -> SE
                # 4 -> N (convergent)
                # 5 -> S (divergent)
                self._print_ne_se_sw_nw(-x, -y, die_width, die_height, ne_se_sw_nw_mask)
                if x >= die_width:
                    self._print_ne_se_sw_nw(x - die_width, -y, die_width, die_height, ne_se_sw_nw_mask)
                if y >= die_height:
                    self._print_ne_se_sw_nw(-x, y - die_height, die_width, die_height, ne_se_sw_nw_mask)
                if x >= die_width and y >= die_height:
                    self._print_ne_se_sw_nw(x - die_width, y - die_height, die_width, die_height, ne_se_sw_nw_mask)
                x_2 += 2 * x * die_width + die_width_2
                x += die_width
            y += die_height

    def _layout(self, wafer_radius, die_width, die_height, die_wafer_horz_center=True, die_wafer_vert_center=True):
        dies_x_left_y_bottom_tuples = []
        x_0_off_dies = not die_wafer_horz_center
        y_0_off_dies = not die_wafer_vert_center
        if y_0_off_dies:
            y = die_height
        else:
            y = die_height / 2
        while y <= wafer_radius:
            if x_0_off_dies:
                x = die_width
            else:
                x = die_width / 2
            x_max_2 = wafer_radius * wafer_radius - y * y
            x_2 = x * x
            die_width_2 = die_width * die_width
            while x_2 <= x_max_2:
                #print(f"A {-x} {-y}", file=sys.stderr)
                dies_x_left_y_bottom_tuples.append((-x, -y))
                if x >= die_width:
                    #print(f"B {x - die_width} {-y}", file=sys.stderr)
                    dies_x_left_y_bottom_tuples.append((x - die_width, -y))
                if y >= die_height:
                    #print(f"C {-x} {y - die_height}", file=sys.stderr)
                    dies_x_left_y_bottom_tuples.append((-x, y - die_height))
                if x >= die_width and y >= die_height:
                    #print(f"D {x - die_width} {y - die_height}", file=sys.stderr)
                    dies_x_left_y_bottom_tuples.append((x - die_width, y - die_height))
                x_2 += 2 * x * die_width + die_width_2
                x += die_width
            y += die_height
        if len(Counter(dies_x_left_y_bottom_tuples)) != len(dies_x_left_y_bottom_tuples):
            raise Exception("wafer_layout._layout() returned a list with duplicate elements")
        dies_x_left_y_bottom_tuples.sort()
        return dies_x_left_y_bottom_tuples


    def main(self):
        parser = argparse.ArgumentParser(description="wafer_layout")
        parser.add_argument("--wafer-radius", "-r", type=float, help="Radius im mm of the wafer")
        parser.add_argument("--die-width", "-w", type=float, help="Width in mm of the die")
        parser.add_argument("--die-height", "-e", type=float, help="Height in mm of the die")
        parser.add_argument("--use-method", "-m", type=int, choices=[1, 2, 3, 41, 42, 43,
            500000, 500100, 501000, 501100, 510000, 510100,
            500001, 500101, 501001, 501101, 510001, 510101,
            500010, 500110, 501010, 501110, 510010, 510110,
            500011, 500111, 501011, 501111, 510011, 510111,
            6, 61, 62,
            905050], help="Method")
        parser.add_argument("--repeat", "-p", type=int, default=1, help="Repetitions")
        parser.add_argument("--no-die-wafer-horz-center", action='store_false', help="Do not lay a column of dies with the middle of the dies aligned with the middle of the wafer.")
        parser.add_argument("--no-die-wafer-vert-center", action='store_false', help="Do not lay a row of dies with the midle of the dies aligned with the middle of the wafer.")
        args = parser.parse_args()
        # print(f"repeat = {args.repeat}", file=sys.stderr)
        #
        # It was seen that the optimization is marginal, with methods 2 and 3
        # showing about the same performance for heavier demands and all
        # methods performing about the same for regular to lo demands, with
        # method 3 slightly better than method 2 and method 2 slightly better
        # than method 1.
        #
        # > for m in 1 2 3; set -l t_i (date +%s%N); ./wafer_layout.py -r 150 -w 5 -e 5 -m $m -p 10000 1>/dev/null 2>&1; set -l t_f (date +%s%N); echo $m (math $t_f - $t_i); end
        # 1 40311854080
        # 2 36248687616
        # 3 36505113600
        # > for m in 1 2 3; set -l t_i (date +%s%N); ./wafer_layout.py -r 150 -w 10 -e 10 -m $m -p 10000 1>/dev/null 2>&1; set -l t_f (date +%s%N); echo $m (math $t_f - $t_i); end
        # 1 7068738560
        # 2 5926357504
        # 3 5893148160
        # > for m in 1 2 3; set -l t_i (date +%s%N); ./wafer_layout.py -r 150 -w 20 -e 20 -m $m -p 10000 1>/dev/null 2>&1; set -l t_f (date +%s%N); echo $m (math $t_f - $t_i); end
        # 1 1876462080
        # 2 1508380672
        # 3 1281078016
        # > for m in 1 2 3; set -l t_i (date +%s%N); ./wafer_layout.py -r 150 -w 20 -e 20 -m $m -p 10000 1>/dev/null 2>&1; set -l t_f (date +%s%N); echo $m (math $t_f - $t_i); end
        # 1 1791659264
        # 2 1332467200
        # 3 1445644032
        # > for m in 1 2 3; set -l t_i (date +%s%N); ./wafer_layout.py -r 150 -w 20 -e 20 -m $m -p 10000 1>/dev/null 2>&1; set -l t_f (date +%s%N); echo $m (math $t_f - $t_i); end
        # 1 1819102976
        # 2 1510850816
        # 3 1268598272
        #
        if args.use_method == 1:
            for i in range(0, args.repeat):
                self._layout_columns(args.wafer_radius, args.die_width, args.die_height)
        elif args.use_method == 2:
            for i in range(0, args.repeat):
                self._layout_columns_halves(args.wafer_radius, args.die_width, args.die_height)
        elif args.use_method == 3:
            for i in range(0, args.repeat):
                self._layout_quarter_mirrored(args.wafer_radius, args.die_width, args.die_height)
        elif args.use_method == 41:
            for i in range(0, args.repeat):
                self._layout_die_aligned(args.wafer_radius, args.die_width, args.die_height, False, True)
        elif args.use_method == 42:
            for i in range(0, args.repeat):
                self._layout_die_aligned(args.wafer_radius, args.die_width, args.die_height, True, False)
        elif args.use_method == 43:
            for i in range(0, args.repeat):
                self._layout_die_aligned(args.wafer_radius, args.die_width, args.die_height, True, True)
        elif args.use_method >= 500000 and args.use_method <= 510111:
            self._layout_arrows(args.wafer_radius, args.die_width, args.die_height, int("0b" + str(args.use_method - 500000), 2))
        elif args.use_method == 6:
            print(self._layout(args.wafer_radius, args.die_width, args.die_height, die_wafer_horz_center=args.no_die_wafer_horz_center, die_wafer_vert_center=args.no_die_wafer_vert_center))
        elif args.use_method == 61:
            for i in range(10, 510, 5):
                for j in range(i, 510, 5):
                    self._layout(150, i / 10, j / 10, die_wafer_horz_center=False, die_wafer_vert_center=False)
                    self._layout(150, i / 10, j / 10, die_wafer_horz_center=False, die_wafer_vert_center=True)
                    self._layout(150, i / 10, j / 10, die_wafer_horz_center=True, die_wafer_vert_center=False)
                    self._layout(150, i / 10, j / 10, die_wafer_horz_center=True, die_wafer_vert_center=True)
                    print('.', end='')
                    # sys.stdout.flush()
        elif args.use_method == 62:
            for i in range(10, 510, 5):
                for j in range(i, 510, 5):
                    print(f"{i / 10} {j / 10} 0 0 {len(self._layout(150, i / 10, j / 10, die_wafer_horz_center=False, die_wafer_vert_center=False))}")
                    print(f"{i / 10} {j / 10} 0 1 {len(self._layout(150, i / 10, j / 10, die_wafer_horz_center=False, die_wafer_vert_center=True))}")
                    print(f"{i / 10} {j / 10} 1 0 {len(self._layout(150, i / 10, j / 10, die_wafer_horz_center=True, die_wafer_vert_center=False))}")
                    print(f"{i / 10} {j / 10} 1 1 {len(self._layout(150, i / 10, j / 10, die_wafer_horz_center=True, die_wafer_vert_center=True))}")
        elif args.use_method == 905050:
            for i in range(10, 510, 5):
                for j in range(i, 510, 5):
                    print(f"{i / 10} {j / 10} 3 {self._layout_quarter_mirrored(150, i / 10, j / 10, count_only=True)}")
                    print(f"{i / 10} {j / 10} 41 {self._layout_die_aligned(150, i / 10, j / 10, True, False, count_only=True)}")
                    print(f"{i / 10} {j / 10} 43 {self._layout_die_aligned(150, i / 10, j / 10, True, True, count_only=True)}")

if __name__ == "__main__":
    sys.exit(wafer_layout().main())
