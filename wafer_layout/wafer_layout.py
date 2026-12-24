#!/usr/bin/env python3

import argparse
import math

class wafer_layout(object):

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

    def main(self):
        parser = argparse.ArgumentParser(description="wafer_layout")
        parser.add_argument("--wafer-radius", "-r", type=float, help="Radius im mm of the wafer")
        parser.add_argument("--die-width", "-w", type=float, help="Width in mm of the die")
        parser.add_argument("--die-height", "-e", type=float, help="Height in mm of the die")
        parser.add_argument("--old-method", "-o", action='store_true', help="Use old method")
        args = parser.parse_args()
        if args.old_method:
            self._layout_columns(args.wafer_radius, args.die_width, args.die_height)
        else:
            self._layout_columns_halves(args.wafer_radius, args.die_width, args.die_height)

if __name__ == "__main__":
    wafer_layout().main()
