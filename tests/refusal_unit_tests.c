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
 * @file refusal_unit_tests.c
 * @brief The unit tests of what gradient_check_list() and gradient_check_block() refuse.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <parameter.h>
#include <test.h>
#include "../include/gradient_check.h"
#include "refusal_unit_tests.h"
#include "test_plane.h"

/**
 * A result that a refusal has to overwrite.
 */
static const struct gradient_check_result used_result = {
  .largest_error = 1.5,
  .value_count = 77,
  .block = 77,
  .place = 77,
  .gradient = 1.5,
  .slope = 1.5,
  .refused_block = 77,
};

/**
 * Check one call that is refused.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param enum gradient_check_status expected
 *   The status.
 * @param const char *name
 *   What is wrong, for the line of the check.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refusal(const struct parameter_block *blocks, size_t block_count, const struct gradient_check_loss *loss, enum gradient_check_status expected, const char *name) {
  struct gradient_check_result result = used_result;
  enum gradient_check_status status = gradient_check_list(blocks, block_count, loss, &result);
  size_t failures = unit_test_report("gradient_check_list() refuses", name, status == expected);
  return failures + check_refused_result(&result, SIZE_MAX, name);
}

/**
 * A wrong number in a field of a loss.
 */
struct wrong_field_case {

  /**
   * What it is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The step, which is right when the limit is wrong.
   *
   * @var double step.
   */
  double step;

  /**
   * The limit.
   *
   * @var double error_limit.
   */
  double error_limit;
};

/**
 * Check the pointers and the fields of the loss. No loss is calculated for a wrong one.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_wrong_calls(void) {
  static const struct wrong_field_case cases[] = {
    {"a step of 0", 0.0, 0.1},
    {"a step below 0", -PLANE_STEP, 0.1},
    {"a step that is NaN", (double)NAN, 0.1},
    {"an infinite step", HUGE_VAL, 0.1},
    {"a limit of 0", PLANE_STEP, 0.0},
    {"a limit below 0", PLANE_STEP, -0.1},
    {"a limit that is NaN", PLANE_STEP, (double)NAN},
    {"an infinite limit", PLANE_STEP, HUGE_VAL},
  };
  struct test_plane plane;
  start_plane(&plane);
  const struct gradient_check_loss right_loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
  size_t failures = check_refusal(NULL, PLANE_BLOCKS, &right_loss, GRADIENT_CHECK_BAD_ARGUMENT, "a list that is NULL");
  failures += check_refusal(NULL, 0, &right_loss, GRADIENT_CHECK_BAD_ARGUMENT, "a list that is NULL with the count 0");
  failures += check_refusal(plane.blocks, PLANE_BLOCKS, NULL, GRADIENT_CHECK_BAD_ARGUMENT, "a loss that is NULL");
  enum gradient_check_status status = gradient_check_list(plane.blocks, PLANE_BLOCKS, &right_loss, NULL);
  failures += unit_test_report("gradient_check_list()", "refuses a place for the result that is NULL", status == GRADIENT_CHECK_BAD_ARGUMENT);
  struct gradient_check_loss loss = right_loss;
  loss.calculate = NULL;
  failures += check_refusal(plane.blocks, PLANE_BLOCKS, &loss, GRADIENT_CHECK_BAD_ARGUMENT, "a loss without a function");
  loss = right_loss;
  loss.formula = (enum gradient_check_formula)0;
  failures += check_refusal(plane.blocks, PLANE_BLOCKS, &loss, GRADIENT_CHECK_BAD_ARGUMENT, "a loss without a formula");
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    loss = right_loss;
    loss.step = cases[i].step;
    loss.error_limit = cases[i].error_limit;
    failures += check_refusal(plane.blocks, PLANE_BLOCKS, &loss, GRADIENT_CHECK_BAD_ARGUMENT, cases[i].name);
  }
  return failures + unit_test_report("gradient_check_list()", "calculates no loss for a call that is refused", plane.call_count == 0);
}

/**
 * Check lists that aren't complete.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_wrong_lists(void) {
  struct test_plane plane;
  start_plane(&plane);
  const struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
  size_t failures = check_refusal(plane.blocks, 0, &loss, GRADIENT_CHECK_NOTHING_TO_COMPARE, "a list without a block");
  plane.blocks[1].name[0] = '\0';
  failures += check_refusal(plane.blocks, PLANE_BLOCKS, &loss, GRADIENT_CHECK_BAD_ARGUMENT, "a list with a block without a name");
  start_plane(&plane);
  plane.blocks[1].count = 0;
  failures += check_refusal(plane.blocks, PLANE_BLOCKS, &loss, GRADIENT_CHECK_BAD_ARGUMENT, "a list with a block without a value");
  start_plane(&plane);
  plane.blocks[1].count = SIZE_MAX;
  failures += check_refusal(plane.blocks, PLANE_BLOCKS, &loss, GRADIENT_CHECK_TOO_LARGE, "a block that is larger than any memory");
  start_plane(&plane);
  plane.blocks[1] = plane.blocks[0];
  failures += check_refusal(plane.blocks, PLANE_BLOCKS, &loss, GRADIENT_CHECK_WRONG_FORM, "a list with one block twice");
  start_plane(&plane);
  plane.blocks[1].gradient = NULL;
  failures += check_refusal(plane.blocks, PLANE_BLOCKS, &loss, GRADIENT_CHECK_WRONG_FORM, "a list where one gradient is missing");
  plane.blocks[0].gradient = NULL;
  plane.blocks[2].gradient = NULL;
  failures += check_refusal(plane.blocks, PLANE_BLOCKS, &loss, GRADIENT_CHECK_BAD_ARGUMENT, "a list without a gradient");
  start_plane(&plane);
  failures += check_refusal(&plane.blocks[2], 1, &loss, GRADIENT_CHECK_NOTHING_TO_COMPARE, "a list of blocks without effect, with the gradient 0");
  return failures + unit_test_report("gradient_check_list()", "calculates no loss for a list that is refused", plane.call_count == 0);
}

/**
 * A number that is refused.
 */
struct wrong_number_case {

  /**
   * What it is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Whether it stands in the gradient and not in the values.
   *
   * @var bool is_gradient.
   */
  bool is_gradient;

  /**
   * Its place among all values.
   *
   * @var size_t place.
   */
  size_t place;

  /**
   * The number.
   *
   * @var double number.
   */
  double number;

  /**
   * The status.
   *
   * @var enum gradient_check_status expected.
   */
  enum gradient_check_status expected;

  /**
   * The place of the block that the result has to name.
   *
   * @var size_t refused_block.
   */
  size_t refused_block;
};

/**
 * Check numbers that are refused, and that the result names their block.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_wrong_numbers(void) {
  static const struct wrong_number_case cases[] = {
    {"a value that is NaN", false, 1, (double)NAN, GRADIENT_CHECK_NOT_FINITE, 0},
    {"an infinite value without effect", false, 4, HUGE_VAL, GRADIENT_CHECK_NOT_FINITE, 2},
    {"a gradient that is NaN", true, 2, (double)NAN, GRADIENT_CHECK_NOT_FINITE, 1},
    {"an infinite gradient", true, 0, -HUGE_VAL, GRADIENT_CHECK_NOT_FINITE, 0},
    {"a value that the step doesn't move", false, 3, 0x1p60, GRADIENT_CHECK_STEP_TOO_SMALL, 1},
  };
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct test_plane plane;
    start_plane(&plane);
    double *numbers = cases[i].is_gradient ? plane.gradient : plane.values;
    numbers[cases[i].place] = cases[i].number;
    struct test_plane before = plane;
    const struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
    struct gradient_check_result result = used_result;
    enum gradient_check_status status = gradient_check_list(plane.blocks, PLANE_BLOCKS, &loss, &result);
    failures += unit_test_report("gradient_check_list() refuses", cases[i].name, status == cases[i].expected);
    failures += check_refused_result(&result, cases[i].refused_block, cases[i].name);
    bool has_same_values = unit_test_are_same_numbers(plane.values, before.values, PLANE_VALUES);
    failures += unit_test_report("each value has its own number after", cases[i].name, has_same_values);
  }
  return failures;
}

/**
 * Check values that a large step moves beyond the largest number. The factor of the value is 0, so
 * the loss itself stays finite.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_infinite_moves(void) {
  struct test_plane plane;
  start_plane(&plane);
  plane.gradient[4] = 1.0;
  plane.values[4] = 1.7e308;
  struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
  loss.step = 1e308;
  struct gradient_check_result result = used_result;
  enum gradient_check_status status = gradient_check_list(&plane.blocks[2], 1, &loss, &result);
  size_t failures = unit_test_report("gradient_check_list() refuses", "a value that is infinite one step up", status == GRADIENT_CHECK_TOO_LARGE);
  failures += check_refused_result(&result, 0, "a value that is infinite one step up");
  plane.values[4] = -1.7e308;
  result = used_result;
  status = gradient_check_list(&plane.blocks[2], 1, &loss, &result);
  failures += unit_test_report("gradient_check_list() refuses", "a value that is infinite one step down", status == GRADIENT_CHECK_TOO_LARGE);
  return failures + check_refused_result(&result, 0, "a value that is infinite one step down");
}

/**
 * Check a block whose gradients are all 0: a forgotten backward pass, unless it has the mark.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_zero_gradient(void) {
  struct test_plane plane;
  start_plane(&plane);
  plane.gradient[2] = 0.0;
  plane.gradient[3] = -0.0;
  const struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
  struct gradient_check_result result = used_result;
  enum gradient_check_status status = gradient_check_list(plane.blocks, PLANE_BLOCKS, &loss, &result);
  size_t failures = unit_test_report("gradient_check_list() refuses", "a block whose gradients are all 0", status == GRADIENT_CHECK_ZERO_GRADIENT && plane.call_count == 0);
  failures += check_refused_result(&result, 1, "a block whose gradients are all 0");
  plane.blocks[1].is_without_effect = true;
  status = gradient_check_list(plane.blocks, PLANE_BLOCKS, &loss, &result);
  bool has_right_result = (result.block == 1 && result.place == 1 && result.largest_error == 4.0 / 3.0);
  return failures + unit_test_report("gradient_check_list()", "finds a wrong mark, because the slopes aren't 0", status == GRADIENT_CHECK_WRONG_GRADIENT && has_right_result);
}

/**
 * A loss that makes a mistake during a check, which has 12 calls with two losses for each value.
 */
struct wrong_loss_case {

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

  /**
   * The status.
   *
   * @var enum gradient_check_status expected.
   */
  enum gradient_check_status expected;

  /**
   * The place of the block that the result has to name, or SIZE_MAX.
   *
   * @var size_t refused_block.
   */
  size_t refused_block;
};

/**
 * Check losses that fail, and losses that aren't the same each time.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_wrong_losses(void) {
  static const struct wrong_loss_case cases[] = {
    {"a loss that is NaN at once", PLANE_MISTAKE_NAN, 0, GRADIENT_CHECK_CALLBACK_FAILED, SIZE_MAX},
    {"a loss that is NaN in the first block", PLANE_MISTAKE_NAN, 1, GRADIENT_CHECK_CALLBACK_FAILED, 0},
    {"a loss that is NaN in the last block", PLANE_MISTAKE_NAN, 10, GRADIENT_CHECK_CALLBACK_FAILED, 2},
    {"a loss that is NaN at the end", PLANE_MISTAKE_NAN, 11, GRADIENT_CHECK_CALLBACK_FAILED, SIZE_MAX},
    {"a loss that is infinite", PLANE_MISTAKE_INFINITE, 6, GRADIENT_CHECK_CALLBACK_FAILED, 1},
    {"a loss that changes the moved value", PLANE_MISTAKE_MOVES_VALUE, 2, GRADIENT_CHECK_LOSS_CHANGES, 0},
    {"a loss that changes a value that is moved later", PLANE_MISTAKE_MOVES_LATER_VALUE, 2, GRADIENT_CHECK_LOSS_CHANGES, SIZE_MAX},
    {"a loss that changes the gradient", PLANE_MISTAKE_MOVES_GRADIENT, 2, GRADIENT_CHECK_LOSS_CHANGES, 0},
    {"a loss that draws random numbers", PLANE_MISTAKE_RANDOM, 0, GRADIENT_CHECK_LOSS_CHANGES, SIZE_MAX},
    {"a loss that learns", PLANE_MISTAKE_LEARNS, 0, GRADIENT_CHECK_LOSS_CHANGES, 1},
  };
  size_t failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct test_plane plane;
    start_plane(&plane);
    plane.mistake = cases[i].mistake;
    plane.wrong_call = cases[i].wrong_call;
    struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
    struct gradient_check_result result = used_result;
    enum gradient_check_status status = gradient_check_list(plane.blocks, PLANE_BLOCKS, &loss, &result);
    failures += unit_test_report("gradient_check_list() refuses", cases[i].name, status == cases[i].expected);
    failures += check_refused_result(&result, cases[i].refused_block, cases[i].name);
  }
  return failures;
}

/**
 * Check what gradient_check_block() refuses.
 *
 * @return size_t
 *   The number of failed checks.
 */
static size_t check_refused_blocks(void) {
  struct test_plane plane;
  start_plane(&plane);
  const struct gradient_check_loss loss = loss_of_plane(&plane, GRADIENT_CHECK_TWO_LOSSES);
  struct gradient_check_result result = used_result;
  enum gradient_check_status status = gradient_check_block(NULL, &loss, &result);
  size_t failures = unit_test_report("gradient_check_block() refuses", "a block that is NULL", status == GRADIENT_CHECK_BAD_ARGUMENT);
  failures += check_refused_result(&result, SIZE_MAX, "a block that is NULL");
  status = gradient_check_block(&plane.blocks[0], &loss, NULL);
  failures += unit_test_report("gradient_check_block() refuses", "a place for the result that is NULL", status == GRADIENT_CHECK_BAD_ARGUMENT);
  const struct parameter_block empty = {.count = 0};
  result = used_result;
  status = gradient_check_block(&empty, &loss, &result);
  failures += unit_test_report("gradient_check_block() refuses", "an empty block", status == GRADIENT_CHECK_BAD_ARGUMENT);
  failures += check_refused_result(&result, SIZE_MAX, "an empty block");
  plane.gradient[1] = (double)NAN;
  result = used_result;
  status = gradient_check_block(&plane.blocks[0], &loss, &result);
  failures += unit_test_report("gradient_check_block() refuses", "a block with a gradient that is NaN", status == GRADIENT_CHECK_NOT_FINITE);
  return failures + check_refused_result(&result, 0, "a block with a gradient that is NaN");
}

/** {@inheritdoc} */
size_t run_refusal_unit_tests(void) {
  size_t failures = check_wrong_calls();
  failures += check_wrong_lists();
  failures += check_wrong_numbers();
  failures += check_infinite_moves();
  failures += check_zero_gradient();
  failures += check_wrong_losses();
  failures += check_refused_blocks();
  return failures;
}
