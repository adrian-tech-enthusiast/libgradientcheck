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
 * @file compare_unit_tests.c
 * @brief The unit tests of gradient_check_list() and gradient_check_block(): right gradients, and
 * wrong ones whose error can be calculated by hand.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <parameter.h>
#include <test.h>
#include "../include/gradient_check.h"
#include "compare_unit_tests.h"
#include "test_plane.h"

/**
 * A gradient for the plane, and what the check has to find. The right one is 3, -2, 0.5, 4 and 0.
 */
struct gradient_case {

  /**
   * What is wrong with it, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The gradient.
   *
   * @var double gradient[PLANE_VALUES].
   */
  double gradient[PLANE_VALUES];

  /**
   * The largest error of a block.
   *
   * @var double error.
   */
  double error;

  /**
   * The place of this block.
   *
   * @var size_t block.
   */
  size_t block;

  /**
   * The place of the value in it.
   *
   * @var size_t place.
   */
  size_t place;

  /**
   * The slope of this value.
   *
   * @var double slope.
   */
  double slope;
};

/**
 * Gradients of the plane.
 */
static const struct gradient_case gradient_cases[] = {
  {"a right gradient", {3.0, -2.0, 0.5, 4.0, 0.0}, 0.0, 0, 0, 3.0},
  {"a wrong sign", {-3.0, -2.0, 0.5, 4.0, 0.0}, 2.0, 0, 0, 3.0},
  {"twice the gradient in one block", {3.0, -2.0, 1.0, 8.0, 0.0}, 0.5, 1, 1, 4.0},
  {"two gradients that changed places", {-2.0, 3.0, 0.5, 4.0, 0.0}, 5.0 / 3.0, 0, 0, 3.0},
  {"one gradient that is 0", {3.0, 0.0, 0.5, 4.0, 0.0}, 2.0 / 3.0, 0, 1, -2.0},
  {"a small gradient that is wrong", {3.0, -2.0, 1.5, 4.0, 0.0}, 0.25, 1, 0, 0.5},
  {"a gradient where there has to be none", {3.0, -2.0, 0.5, 4.0, 0.25}, 0.0625, 2, 0, 0.0},
  {"two wrong blocks, the second one more", {3.0, -1.0, 0.5, 2.0, 0.0}, 0.5, 1, 1, 4.0},
  {"two wrong blocks, the first one more", {1.0, -2.0, 0.5, 3.0, 0.0}, 2.0 / 3.0, 0, 0, 3.0},
  {"two blocks that are equally wrong", {1.5, -2.0, 0.5, 2.0, 0.0}, 0.5, 0, 0, 3.0},
};

/**
 * Check a gradient with one formula.
 *
 * @param const struct gradient_case *row
 *   The gradient, and what has to be found.
 * @param enum gradient_check_formula formula
 *   The formula.
 * @param const char *subject
 *   What the line of the check begins with.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_gradient(const struct gradient_case *row, enum gradient_check_formula formula, const char *subject) {
  struct test_plane plane;
  start_plane(&plane);
  memcpy(plane.gradient, row->gradient, sizeof(row->gradient));
  struct test_plane before = plane;
  const struct gradient_check_loss loss = loss_of_plane(&plane, formula);
  struct gradient_check_result result;
  enum gradient_check_status status = gradient_check_list(plane.blocks, PLANE_BLOCKS, &loss, &result);
  enum gradient_check_status expected = (row->error == 0.0) ? GRADIENT_CHECK_OK : GRADIENT_CHECK_WRONG_GRADIENT;
  size_t gradient_place = (2 * row->block) + row->place;
  bool has_right_place = (result.block == row->block && result.place == row->place);
  bool has_right_numbers = (result.largest_error == row->error && result.gradient == row->gradient[gradient_place] && result.slope == row->slope);
  int failures = unit_test_report(subject, status == expected, row->name);
  failures += unit_test_report((formula == GRADIENT_CHECK_TWO_LOSSES) ? "two losses name the place of" : "four losses name the place of", has_right_place, row->name);
  failures += unit_test_report((formula == GRADIENT_CHECK_TWO_LOSSES) ? "two losses give the numbers of" : "four losses give the numbers of", has_right_numbers, row->name);
  bool is_counted = (result.value_count == PLANE_VALUES && result.refused_block == SIZE_MAX);
  bool has_right_calls = (plane.call_count == 2 + (PLANE_VALUES * (size_t)formula));
  failures += unit_test_report((formula == GRADIENT_CHECK_TWO_LOSSES) ? "two losses compare each value of" : "four losses compare each value of", is_counted && has_right_calls, row->name);
  bool has_same_values = unit_test_are_same_numbers(plane.values, before.values, PLANE_VALUES);
  bool has_same_gradient = unit_test_are_same_numbers(plane.gradient, before.gradient, PLANE_VALUES);
  return failures + unit_test_report((formula == GRADIENT_CHECK_TWO_LOSSES) ? "two losses change nothing with" : "four losses change nothing with", has_same_values && has_same_gradient, row->name);
}

/**
 * Check every gradient with both formulas.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_gradients(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(gradient_cases) / sizeof(gradient_cases[0]); i++) {
    failures += check_gradient(&gradient_cases[i], GRADIENT_CHECK_TWO_LOSSES, "two losses tell apart");
    failures += check_gradient(&gradient_cases[i], GRADIENT_CHECK_FOUR_LOSSES, "four losses tell apart");
  }
  return failures;
}

/**
 * Check that an error has to be below the limit: the same number is too large.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_limit(void) {
  struct test_plane plane;
  start_plane(&plane);
  plane.gradient[3] = 2.0;
  struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
  struct gradient_check_result result;
  loss.error_limit = 0.5;
  enum gradient_check_status status = gradient_check_list(plane.blocks, PLANE_BLOCKS, &loss, &result);
  int failures = unit_test_report("gradient_check_list()", status == GRADIENT_CHECK_WRONG_GRADIENT && result.largest_error == 0.5, "an error that is as large as the limit is too large");
  loss.error_limit = 0.5 + 0x1p-52;
  status = gradient_check_list(plane.blocks, PLANE_BLOCKS, &loss, &result);
  return failures + unit_test_report("gradient_check_list()", status == GRADIENT_CHECK_OK && result.largest_error == 0.5, "an error right below the limit isn't");
}

/**
 * Check a gradient that is very much larger than every slope: no number on the way is infinite.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_huge_gradient(void) {
  struct test_plane plane;
  start_plane(&plane);
  plane.gradient[2] = 1e308;
  struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
  struct gradient_check_result result;
  enum gradient_check_status status = gradient_check_list(plane.blocks, PLANE_BLOCKS, &loss, &result);
  return unit_test_report("gradient_check_list()", status == GRADIENT_CHECK_WRONG_GRADIENT && result.largest_error == 1.0 && result.place == 0, "a gradient that is far too large has the error 1");
}

/**
 * Check that one block gives the same as a list with only this block, with a name and without one.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_single_block(void) {
  struct test_plane plane;
  start_plane(&plane);
  plane.gradient[3] = 3.0;
  const struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_FOUR_LOSSES);
  struct gradient_check_result listed;
  enum gradient_check_status status = gradient_check_list(&plane.blocks[1], 1, &loss, &listed);
  int failures = unit_test_report("gradient_check_list()", status == GRADIENT_CHECK_WRONG_GRADIENT && listed.largest_error == 0.25 && listed.block == 0, "a list of one block");
  struct gradient_check_result single;
  status = gradient_check_block(&plane.blocks[1], &loss, &single);
  bool has_same_place = (single.block == 0 && single.place == listed.place && single.value_count == 2);
  failures += unit_test_report("gradient_check_block()", status == GRADIENT_CHECK_WRONG_GRADIENT && has_same_place && single.largest_error == listed.largest_error, "gives the same as the list");
  const struct parameter_block unnamed = {.values = &plane.values[2], .gradient = &plane.gradient[2], .count = 2};
  status = gradient_check_block(&unnamed, &loss, &single);
  has_same_place = (single.block == 0 && single.place == listed.place && single.value_count == 2);
  failures += unit_test_report("gradient_check_block()", status == GRADIENT_CHECK_WRONG_GRADIENT && has_same_place && single.largest_error == listed.largest_error, "needs no name");
  plane.gradient[3] = 4.0;
  status = gradient_check_block(&unnamed, &loss, &single);
  failures += unit_test_report("gradient_check_block()", status == GRADIENT_CHECK_OK && single.largest_error == 0.0, "says when a gradient is right");
  plane.gradient[1] = -1.0;
  const struct parameter_block negative = {.values = &plane.values[1], .gradient = &plane.gradient[1], .count = 1};
  status = gradient_check_block(&negative, &loss, &single);
  return failures + unit_test_report("gradient_check_block()", status == GRADIENT_CHECK_WRONG_GRADIENT && single.largest_error == 0.5, "divides by a size, also when every slope is below 0");
}

/**
 * A parabola: the square of the distance to its lowest place.
 */
struct parabola {

  /**
   * The value.
   *
   * @var double number.
   */
  double number;

  /**
   * The lowest place.
   *
   * @var double lowest.
   */
  double lowest;
};

/**
 * Calculate the height of a parabola.
 *
 * @param void *context
 *   The struct parabola.
 *
 * @return double
 *   The height.
 */
static double calculate_parabola(void *context) {
  const struct parabola *parabola = context;
  double distance = parabola->number - parabola->lowest;
  return distance * distance;
}

/**
 * A large value with a right gradient.
 */
struct large_value_case {

  /**
   * What it is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The value.
   *
   * @var double number.
   */
  double number;

  /**
   * The formula.
   *
   * @var enum gradient_check_formula formula.
   */
  enum gradient_check_formula formula;

  /**
   * The step.
   *
   * @var double step.
   */
  double step;

  /**
   * The limit for the error.
   *
   * @var double error_limit.
   */
  double error_limit;

  /**
   * The status.
   *
   * @var enum gradient_check_status expected.
   */
  enum gradient_check_status expected;
};

/**
 * Check that a right gradient of a large value is never called wrong. When the digits of the value
 * end too near to those of the step, nothing is known about the gradient. The border is half of the
 * limit: around 1.5 * 2^52, the real move for a step of 49.6 is 0.81 % longer.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_large_values(void) {
  static const struct large_value_case cases[] = {
    {"two losses at 100,000.7", 100000.7, GRADIENT_CHECK_TWO_LOSSES, 1e-5, 1e-6, GRADIENT_CHECK_OK},
    {"two losses at 1,000,000.7", 1000000.7, GRADIENT_CHECK_TWO_LOSSES, 1e-5, 1e-6, GRADIENT_CHECK_STEP_TOO_SMALL},
    {"two losses at 100,000,000.7", 100000000.7, GRADIENT_CHECK_TWO_LOSSES, 1e-5, 1e-6, GRADIENT_CHECK_STEP_TOO_SMALL},
    {"four losses at 100,000.7", 100000.7, GRADIENT_CHECK_FOUR_LOSSES, 1e-3, 1e-6, GRADIENT_CHECK_OK},
    {"four losses at 1,000,000.7", 1000000.7, GRADIENT_CHECK_FOUR_LOSSES, 1e-3, 1e-6, GRADIENT_CHECK_OK},
    {"four losses at 100,000,000.7", 100000000.7, GRADIENT_CHECK_FOUR_LOSSES, 1e-3, 1e-6, GRADIENT_CHECK_STEP_TOO_SMALL},
    {"a move error just below half of the limit", 0x1.8p52, GRADIENT_CHECK_TWO_LOSSES, 49.6, 0.0165, GRADIENT_CHECK_OK},
    {"a move error just above half of the limit", 0x1.8p52, GRADIENT_CHECK_TWO_LOSSES, 49.6, 0.0158, GRADIENT_CHECK_STEP_TOO_SMALL},
    {"a move error of 1.3 %, and a limit of 50 %", 0x1.8p52, GRADIENT_CHECK_TWO_LOSSES, 30.4, 0.5, GRADIENT_CHECK_STEP_TOO_SMALL},
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct parabola parabola = {.number = cases[i].number, .lowest = cases[i].number - 1.0};
    double gradient = 2.0;
    const struct parameter_block block = {.values = &parabola.number, .gradient = &gradient, .count = 1};
    const struct gradient_check_loss loss = {.calculate = calculate_parabola, .context = &parabola, .formula = cases[i].formula, .step = cases[i].step, .error_limit = cases[i].error_limit};
    struct gradient_check_result result;
    enum gradient_check_status status = gradient_check_block(&block, &loss, &result);
    failures += unit_test_report("gradient_check_block()", status == cases[i].expected, cases[i].name);
  }
  return failures;
}

/** {@inheritdoc} */
int run_compare_unit_tests(void) {
  int failures = check_gradients();
  failures += check_limit();
  failures += check_huge_gradient();
  failures += check_single_block();
  failures += check_large_values();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
