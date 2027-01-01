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
 * @file slope_unit_tests.c
 * @brief The unit tests of gradient_check_measure_slope().
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <test.h>
#include "../include/gradient_check.h"
#include "slope_unit_tests.h"
#include "test_plane.h"

/**
 * A number and the power that is taken of it.
 */
struct power {

  /**
   * The number.
   *
   * @var double number.
   */
  double number;

  /**
   * The exponent.
   *
   * @var int exponent.
   */
  int exponent;
};

/**
 * Calculate a power.
 *
 * @param void *context
 *   The struct power.
 *
 * @return double
 *   The power.
 */
static double calculate_power(void *context) {
  const struct power *power = context;
  double product = 1.0;
  for (int i = 0; i < power->exponent; i++) {
    product *= power->number;
  }
  return product;
}

/**
 * Give the number itself when it is above 0, and 0 otherwise.
 *
 * @param void *context
 *   The number.
 *
 * @return double
 *   The larger one of it and 0.
 */
static double calculate_kink(void *context) {
  const double *number = context;
  return fmax(0.0, *number);
}

/**
 * Jump from the largest numbers below 0 to those above it.
 *
 * @param void *context
 *   The number.
 *
 * @return double
 *   1.5e308 with the sign of the number.
 */
static double calculate_jump(void *context) {
  const double *number = context;
  return (*number > 0.0) ? 1.5e308 : -1.5e308;
}

/**
 * A slope of a power that can be calculated by hand.
 */
struct power_case {

  /**
   * What it shows, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The exponent. The number is 1.
   *
   * @var int exponent.
   */
  int exponent;

  /**
   * The formula.
   *
   * @var enum gradient_check_formula formula.
   */
  enum gradient_check_formula formula;

  /**
   * The slope that the formula gives with a step of 1/8.
   *
   * @var double expected.
   */
  double expected;
};

/**
 * Check both formulas with powers of 1 and a step of 1/8, where nothing is rounded. Two losses are
 * exact up to the second power, and add the second power of the step to the slope of the third one.
 * Four losses are exact up to the fourth power, and take four times the fourth power of the step
 * from the slope of the fifth one.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_formulas(void) {
  static const struct power_case cases[] = {
    {"two losses, the second power", 2, GRADIENT_CHECK_TWO_LOSSES, 2.0},
    {"two losses, the third power", 3, GRADIENT_CHECK_TWO_LOSSES, 3.0 + 1.0 / 64.0},
    {"four losses, the third power", 3, GRADIENT_CHECK_FOUR_LOSSES, 3.0},
    {"four losses, the fourth power", 4, GRADIENT_CHECK_FOUR_LOSSES, 4.0},
    {"four losses, the fifth power", 5, GRADIENT_CHECK_FOUR_LOSSES, 5.0 - 4.0 / 4096.0},
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct power power = {.number = 1.0, .exponent = cases[i].exponent};
    const struct gradient_check_loss loss = {.calculate = calculate_power, .context = &power, .formula = cases[i].formula, .step = 0.125};
    double slope = gradient_check_measure_slope(&loss, &power.number);
    failures += unit_test_value(cases[i].name, slope, cases[i].expected, 0.0);
    failures += unit_test_report("the value has its own number again after", power.number == 1.0, cases[i].name);
  }
  return failures;
}

/**
 * Check the slopes that are 0 or not there, and how many losses a slope needs.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_special_slopes(void) {
  double number = 0.0;
  struct gradient_check_loss loss = {.calculate = calculate_kink, .context = &number, .formula = GRADIENT_CHECK_TWO_LOSSES, .step = 0.125};
  double slope = gradient_check_measure_slope(&loss, &number);
  int failures = unit_test_value("two losses at a kink give the mean of its two slopes", slope, 0.5, 0.0);
  loss.formula = GRADIENT_CHECK_FOUR_LOSSES;
  slope = gradient_check_measure_slope(&loss, &number);
  failures += unit_test_value("four losses at a kink give the mean of its two slopes", slope, 0.5, 0.0);

  struct test_plane plane;
  start_plane(&plane);
  loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
  slope = gradient_check_measure_slope(&loss, &plane.values[4]);
  failures += unit_test_value("a value without effect has the slope 0", slope, 0.0, 0.0);
  failures += unit_test_report("gradient_check_measure_slope()", plane.call_count == 4, "two losses for the slope, one before and one after");
  start_plane(&plane);
  loss = loss_of_plane(&plane, GRADIENT_CHECK_FOUR_LOSSES);
  slope = gradient_check_measure_slope(&loss, &plane.values[3]);
  failures += unit_test_value("the slope of a plane is its factor", slope, 4.0, 0.0);
  return failures + unit_test_report("gradient_check_measure_slope()", plane.call_count == 6, "four losses for the slope, one before and one after");
}

/**
 * Check that the limit has no meaning for a single slope.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_unused_limit(void) {
  struct test_plane plane;
  start_plane(&plane);
  struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
  loss.error_limit = (double)NAN;
  double slope = gradient_check_measure_slope(&loss, &plane.values[0]);
  return unit_test_value("gradient_check_measure_slope() doesn't look at the limit", slope, 3.0, 0.0);
}

/**
 * A number for a field that a loss can't have.
 */
struct refused_number {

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
 * Check every argument that is refused.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_arguments(void) {
  static const struct refused_number steps[] = {
    {"a step of 0", 0.0},
    {"a step below 0", -0.001},
    {"a step that is NaN", (double)NAN},
    {"an infinite step", HUGE_VAL},
  };
  static const struct refused_number values[] = {
    {"a value that is NaN", (double)NAN},
    {"an infinite value", -HUGE_VAL},
    {"a value that the step doesn't move", 0x1p60},
    {"a value that the step moves by another distance", 0x1p43 + 0x1p-9},
    {"a value that the step moves only up", -0x1p43},
    {"a value that the step moves only down", 0x1p43},
  };
  struct test_plane plane;
  start_plane(&plane);
  const struct gradient_check_loss right_loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
  double slope = gradient_check_measure_slope(NULL, &plane.values[0]);
  int failures = unit_test_value("gradient_check_measure_slope() without a loss", slope, (double)NAN, 0.0);
  slope = gradient_check_measure_slope(&right_loss, NULL);
  failures += unit_test_value("gradient_check_measure_slope() without a value", slope, (double)NAN, 0.0);
  struct gradient_check_loss loss = right_loss;
  loss.calculate = NULL;
  slope = gradient_check_measure_slope(&loss, &plane.values[0]);
  failures += unit_test_value("gradient_check_measure_slope() without a function", slope, (double)NAN, 0.0);
  for (int formula = 0; formula < 6; formula++) {
    loss = right_loss;
    loss.formula = (enum gradient_check_formula)formula;
    slope = gradient_check_measure_slope(&loss, &plane.values[0]);
    double expected = (formula == 2 || formula == 4) ? 3.0 : (double)NAN;
    char name[] = "gradient_check_measure_slope() with the formula 0";
    name[sizeof(name) - 2] = (char)('0' + formula);
    failures += unit_test_value(name, slope, expected, 0.0);
  }
  for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
    loss = right_loss;
    loss.step = steps[i].number;
    slope = gradient_check_measure_slope(&loss, &plane.values[0]);
    failures += unit_test_value(steps[i].name, slope, (double)NAN, 0.0);
  }
  for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
    plane.values[0] = values[i].number;
    slope = gradient_check_measure_slope(&right_loss, &plane.values[0]);
    failures += unit_test_value(values[i].name, slope, (double)NAN, 0.0);
    bool is_same = unit_test_is_same_number(plane.values[0], values[i].number);
    failures += unit_test_report("the value keeps its number for", is_same, values[i].name);
  }
  return failures;
}

/**
 * A loss that fails on the way.
 */
struct failing_loss_case {

  /**
   * What it does, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The mistake.
   *
   * @var enum plane_mistake mistake.
   */
  enum plane_mistake mistake;

  /**
   * The call with it.
   *
   * @var size_t wrong_call.
   */
  size_t wrong_call;
};

/**
 * Check a loss that fails in each of its six calls, and one that isn't the same each time.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_failing_losses(void) {
  static const struct failing_loss_case cases[] = {
    {"a loss that is NaN before the slope", PLANE_MISTAKE_NAN, 0},
    {"a loss that is NaN at the first step", PLANE_MISTAKE_NAN, 1},
    {"a loss that is NaN at the second step", PLANE_MISTAKE_NAN, 2},
    {"a loss that is NaN at the third step", PLANE_MISTAKE_NAN, 3},
    {"a loss that is NaN at the last step", PLANE_MISTAKE_NAN, 4},
    {"a loss that is NaN after the slope", PLANE_MISTAKE_NAN, 5},
    {"a loss that is infinite", PLANE_MISTAKE_INFINITE, 2},
    {"a loss that changes the moved value", PLANE_MISTAKE_MOVES_VALUE, 3},
    {"a loss that changes another value", PLANE_MISTAKE_MOVES_LATER_VALUE, 4},
    {"a loss that draws random numbers", PLANE_MISTAKE_RANDOM, 0},
    {"a loss that learns", PLANE_MISTAKE_LEARNS, 0},
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct test_plane plane;
    start_plane(&plane);
    plane.mistake = cases[i].mistake;
    plane.wrong_call = cases[i].wrong_call;
    const struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_FOUR_LOSSES);
    double slope = gradient_check_measure_slope(&loss, &plane.values[0]);
    failures += unit_test_value(cases[i].name, slope, (double)NAN, 0.0);
    failures += unit_test_report("the value has its own number again after", plane.values[0] == 0.25, cases[i].name);
  }
  return failures;
}

/**
 * Check numbers that become infinite on the way.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_infinite_numbers(void) {
  double number = 0.0;
  struct gradient_check_loss loss = {.calculate = calculate_jump, .context = &number, .formula = GRADIENT_CHECK_TWO_LOSSES, .step = 0.125};
  double slope = gradient_check_measure_slope(&loss, &number);
  int failures = unit_test_value("a difference of two losses that is infinite", slope, (double)NAN, 0.0);
  loss.calculate = calculate_kink;
  loss.step = 1e308;
  number = 1.7e308;
  slope = gradient_check_measure_slope(&loss, &number);
  failures += unit_test_value("a value that is infinite one step up", slope, (double)NAN, 0.0);
  number = -1.7e308;
  slope = gradient_check_measure_slope(&loss, &number);
  failures += unit_test_value("a value that is infinite one step down", slope, (double)NAN, 0.0);
  failures += unit_test_value("it keeps its number", number, -1.7e308, 0.0);
  loss.calculate = calculate_jump;
  loss.step = 0.25e308;
  loss.formula = GRADIENT_CHECK_FOUR_LOSSES;
  number = 1.5e308;
  slope = gradient_check_measure_slope(&loss, &number);
  failures += unit_test_value("a value that is infinite two steps up", slope, (double)NAN, 0.0);
  return failures + unit_test_value("it has its own number again", number, 1.5e308, 0.0);
}

/**
 * A value that is so large that its digits end near those of the step.
 */
struct real_move_case {

  /**
   * What it shows, for the line of the check.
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
   * The step.
   *
   * @var double step.
   */
  double step;

  /**
   * The formula.
   *
   * @var enum gradient_check_formula formula.
   */
  enum gradient_check_formula formula;

  /**
   * The slope, or NaN for a refusal.
   *
   * @var double expected.
   */
  double expected;
};

/**
 * Check how far a real move may be from its step. Around 1.5 * 2^52, a double has no digits behind
 * the point, so a step of 49.6 moves a value by 50, and one of 30.4 by 30.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_real_moves(void) {
  static const struct real_move_case cases[] = {
    {"two losses, and a move that is 0.8 % longer", 0x1.8p52, 49.6, GRADIENT_CHECK_TWO_LOSSES, 100.0 / 99.2},
    {"two losses, and a move that is 1.3 % shorter", 0x1.8p52, 30.4, GRADIENT_CHECK_TWO_LOSSES, (double)NAN},
    {"four losses, and a move that is 1.3 % shorter", 0x1.8p52, 30.4, GRADIENT_CHECK_FOUR_LOSSES, (double)NAN},
    {"two losses, and a second step that nobody takes", 0x1p53 - 1.0, 1.0, GRADIENT_CHECK_TWO_LOSSES, 1.0},
    {"four losses, and a second step of half its length", 0x1p53 - 1.0, 1.0, GRADIENT_CHECK_FOUR_LOSSES, (double)NAN},
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    double number = cases[i].number;
    const struct gradient_check_loss loss = {.calculate = calculate_kink, .context = &number, .formula = cases[i].formula, .step = cases[i].step};
    double slope = gradient_check_measure_slope(&loss, &number);
    failures += unit_test_value(cases[i].name, slope, cases[i].expected, 0.0);
  }
  return failures;
}

/**
 * Check that a value has its own number again when its moves are rounded: from 0.0001, one step or
 * two steps of 0.001 down and up again end beside it.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_rounded_moves(void) {
  struct power power = {.number = 1e-4, .exponent = 1};
  struct gradient_check_loss loss = {.calculate = calculate_power, .context = &power, .formula = GRADIENT_CHECK_TWO_LOSSES, .step = 1e-3};
  double slope = gradient_check_measure_slope(&loss, &power.number);
  int failures = unit_test_value("two losses, and moves that are rounded", slope, 1.0, 1e-12);
  failures += unit_test_value("two losses leave its own number", power.number, 1e-4, 0.0);
  loss.formula = GRADIENT_CHECK_FOUR_LOSSES;
  slope = gradient_check_measure_slope(&loss, &power.number);
  failures += unit_test_value("four losses, and moves that are rounded", slope, 1.0, 1e-12);
  return failures + unit_test_value("four losses leave its own number", power.number, 1e-4, 0.0);
}

/** {@inheritdoc} */
int run_slope_unit_tests(void) {
  int failures = check_formulas();
  failures += check_special_slopes();
  failures += check_unused_limit();
  failures += check_refused_arguments();
  failures += check_failing_losses();
  failures += check_infinite_numbers();
  failures += check_real_moves();
  failures += check_rounded_moves();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
