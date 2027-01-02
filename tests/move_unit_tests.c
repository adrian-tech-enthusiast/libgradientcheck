/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file move_unit_tests.c
 * @brief The unit tests of gradient_check_move_values(): the moves themselves, what is refused, and
 * a generator that fails.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <test.h>
#include "../include/gradient_check.h"
#include "move_unit_tests.h"
#include "test_plane.h"

/**
 * A generator that gives the numbers of an array.
 */
struct number_list {

  /**
   * The numbers, one for each value of the plane.
   *
   * @var double numbers[PLANE_VALUES].
   */
  double numbers[PLANE_VALUES];

  /**
   * How many of them were drawn.
   *
   * @var size_t draw_count.
   */
  size_t draw_count;
};

/**
 * Give the next number of a list.
 *
 * @param void *context
 *   The struct number_list.
 *
 * @return double
 *   The number, or NaN behind the last one.
 */
static double draw_number(void *context) {
  struct number_list *list = context;
  double number = (list->draw_count < PLANE_VALUES) ? list->numbers[list->draw_count] : (double)NAN;
  list->draw_count++;
  return number;
}

/**
 * A number that is refused.
 */
struct number_case {

  /**
   * What it is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The number.
   *
   * @var double number.
   */
  double number;
};

/**
 * The lowest number of a generator, some between, and the highest one.
 */
static const double right_numbers[PLANE_VALUES] = {0.0, 0.25, 0.5, 0.1, 0x1.fffffffffffffp-1};

/**
 * The values of the plane after a move of 0.1 at most with these numbers: 0.25 - 0.1, -1.5 - 0.05,
 * 2, 0.125 - 0.08 and -0.75 + 0.1, rounded as a double rounds them. The fourth one has other last
 * bits when the move is calculated in another order, such as 2 * 0.1 * 0.1 - 0.1.
 */
static const double moved_values[PLANE_VALUES] = {0x1.3333333333333p-3, -0x1.8cccccccccccdp+0, 2.0, 0x1.70a3d70a3d708p-5, -0x1.4cccccccccccdp-1};

/**
 * Check where the values stand after a move, and that the gradient stays. A list without a gradient
 * is moved alike.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_moves(void) {
  size_t failures = 0;
  for (int i = 0; i < 2; i++) {
    struct test_plane plane;
    start_plane(&plane);
    struct test_plane before = plane;
    for (size_t j = 0; j < PLANE_BLOCKS && i == 1; j++) {
      plane.blocks[j].gradient = NULL;
    }
    struct number_list list = {.draw_count = 0};
    memcpy(list.numbers, right_numbers, sizeof(right_numbers));
    enum gradient_check_status status = gradient_check_move_values(plane.blocks, PLANE_BLOCKS, draw_number, &list, 0.1);
    unit_test_begin_case((i == 0) ? "a list with a gradient" : "a list without one");
    failures += unit_test_report("gradient_check_move_values()", "moves each value", status == GRADIENT_CHECK_OK);
    failures += unit_test_size("how many numbers it draws", list.draw_count, PLANE_VALUES);
    failures += unit_test_identical("the values afterwards", plane.values, moved_values, PLANE_VALUES);
    failures += unit_test_identical("the gradient afterwards", plane.gradient, before.gradient, PLANE_VALUES);
    unit_test_end_case();
  }
  return failures;
}

/**
 * Check the moves that leave a value as it is: one that the rounding takes away, and those of a
 * generator that always gives 0.5.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_lost_moves(void) {
  struct test_plane plane;
  start_plane(&plane);
  plane.values[4] = 1e17;
  struct test_plane before = plane;
  struct number_list list = {.draw_count = 0};
  memcpy(list.numbers, right_numbers, sizeof(right_numbers));
  enum gradient_check_status status = gradient_check_move_values(plane.blocks, PLANE_BLOCKS, draw_number, &list, 0.1);
  size_t failures = unit_test_report("gradient_check_move_values()", "takes a value that is too large for its move", status == GRADIENT_CHECK_OK);
  failures += unit_test_value("a value that is too large for its move", plane.values[4], 1e17);
  failures += unit_test_value("the value in front of it", plane.values[3], moved_values[3]);
  plane = before;
  list = (struct number_list){.numbers = {0.5, 0.5, 0.5, 0.5, 0.5}};
  status = gradient_check_move_values(plane.blocks, PLANE_BLOCKS, draw_number, &list, 0.1);
  failures += unit_test_report("gradient_check_move_values()", "takes a generator that always gives 0.5", status == GRADIENT_CHECK_OK);
  return failures + unit_test_identical("the values after moves of 0", plane.values, before.values, PLANE_VALUES);
}

/**
 * Check a call that is refused before anything happens: no number is drawn, and no value moves.
 *
 * @param const struct test_plane *plane
 *   The plane, whose list is used.
 * @param size_t block_count
 *   How many blocks the call gets.
 * @param double largest_move
 *   The largest move.
 * @param enum gradient_check_status expected
 *   The status.
 * @param const char *name
 *   What is wrong, for the line of the check.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refusal(const struct test_plane *plane, size_t block_count, double largest_move, enum gradient_check_status expected, const char *name) {
  struct test_plane before = *plane;
  struct number_list list = {.draw_count = 0};
  memcpy(list.numbers, right_numbers, sizeof(right_numbers));
  enum gradient_check_status status = gradient_check_move_values(plane->blocks, block_count, draw_number, &list, largest_move);
  size_t failures = unit_test_report("gradient_check_move_values() refuses", name, status == expected);
  bool has_same_values = unit_test_are_same_numbers(plane->values, before.values, PLANE_VALUES);
  return failures + unit_test_report("no value moves, and no number is drawn for", name, has_same_values && list.draw_count == 0);
}

/**
 * Check the largest moves and the pointers that are refused.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_wrong_arguments(void) {
  static const struct number_case cases[] = {
    {"a largest move of 0", 0.0},
    {"a largest move below 0", -0.1},
    {"a largest move that is NaN", (double)NAN},
    {"an infinite largest move", HUGE_VAL},
  };
  struct test_plane plane;
  start_plane(&plane);
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failures += check_refusal(&plane, PLANE_BLOCKS, cases[i].number, GRADIENT_CHECK_BAD_ARGUMENT, cases[i].name);
  }
  struct number_list list = {.draw_count = 0};
  enum gradient_check_status status = gradient_check_move_values(plane.blocks, PLANE_BLOCKS, NULL, &list, 0.1);
  failures += unit_test_report("gradient_check_move_values() refuses", "a call without a generator", status == GRADIENT_CHECK_BAD_ARGUMENT);
  status = gradient_check_move_values(NULL, PLANE_BLOCKS, draw_number, &list, 0.1);
  failures += unit_test_report("gradient_check_move_values() refuses", "a call without a list", status == GRADIENT_CHECK_BAD_ARGUMENT);
  status = gradient_check_move_values(NULL, 0, draw_number, &list, 0.1);
  failures += unit_test_report("gradient_check_move_values() refuses", "a call without a list, also with the count 0", status == GRADIENT_CHECK_BAD_ARGUMENT);
  return failures + unit_test_size("the numbers that these three calls draw", list.draw_count, 0);
}

/**
 * Check lists and values that are refused. The wrong one stands in the last block, so the blocks
 * before it would have moved already.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_wrong_lists(void) {
  struct test_plane plane;
  start_plane(&plane);
  size_t failures = check_refusal(&plane, 0, 0.1, GRADIENT_CHECK_NOTHING_TO_COMPARE, "a list without a block");
  plane.blocks[2].values = NULL;
  failures += check_refusal(&plane, PLANE_BLOCKS, 0.1, GRADIENT_CHECK_BAD_ARGUMENT, "a block without values");
  start_plane(&plane);
  plane.blocks[2].count = SIZE_MAX;
  failures += check_refusal(&plane, PLANE_BLOCKS, 0.1, GRADIENT_CHECK_TOO_LARGE, "a block that is larger than any memory");
  start_plane(&plane);
  plane.blocks[2] = plane.blocks[0];
  failures += check_refusal(&plane, PLANE_BLOCKS, 0.1, GRADIENT_CHECK_WRONG_FORM, "a list with one block twice");
  start_plane(&plane);
  plane.values[4] = (double)NAN;
  failures += check_refusal(&plane, PLANE_BLOCKS, 0.1, GRADIENT_CHECK_NOT_FINITE, "a value that is NaN");
  plane.values[4] = -HUGE_VAL;
  failures += check_refusal(&plane, PLANE_BLOCKS, 0.1, GRADIENT_CHECK_NOT_FINITE, "an infinite value");
  plane.values[4] = -1.7e308;
  failures += check_refusal(&plane, PLANE_BLOCKS, 1e307, GRADIENT_CHECK_TOO_LARGE, "a value that the move could make infinite");
  struct number_list list = {.draw_count = 0};
  enum gradient_check_status status = gradient_check_move_values(plane.blocks, PLANE_BLOCKS, draw_number, &list, 1e306);
  return failures + unit_test_report("gradient_check_move_values()", "takes a large value that stays finite", status == GRADIENT_CHECK_OK && list.draw_count == PLANE_VALUES);
}

/**
 * Check a generator that gives a number outside of [0, 1) for the fourth value: the three before it
 * have moved, and the others stand where they were.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_wrong_numbers(void) {
  static const struct number_case cases[] = {
    {"a number of 1", 1.0},
    {"a number below 0", -0x1p-60},
    {"a number that is NaN", (double)NAN},
  };
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct test_plane plane;
    start_plane(&plane);
    double expected[PLANE_VALUES];
    memcpy(expected, plane.values, sizeof(expected));
    memcpy(expected, moved_values, 3 * sizeof(double));
    struct number_list list = {.draw_count = 0};
    memcpy(list.numbers, right_numbers, sizeof(right_numbers));
    list.numbers[3] = cases[i].number;
    enum gradient_check_status status = gradient_check_move_values(plane.blocks, PLANE_BLOCKS, draw_number, &list, 0.1);
    unit_test_begin_case(cases[i].name);
    failures += unit_test_report("gradient_check_move_values()", "says that the generator failed", status == GRADIENT_CHECK_CALLBACK_FAILED);
    failures += unit_test_size("how many numbers it draws", list.draw_count, 4);
    failures += unit_test_identical("the values afterwards", plane.values, expected, PLANE_VALUES);
    unit_test_end_case();
  }
  return failures;
}

/** {@inheritdoc} */
size_t run_move_unit_tests(void) {
  size_t failures = check_moves();
  failures += check_wrong_arguments();
  failures += check_lost_moves();
  failures += check_wrong_lists();
  return failures + check_wrong_numbers();
}
