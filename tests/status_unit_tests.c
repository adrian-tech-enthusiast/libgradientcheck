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
 * @file status_unit_tests.c
 * @brief The tests of the sentences for the statuses.
 */

#include <stddef.h>
#include <test.h>
#include "../include/gradient_check_status_codes.h"
#include "status_unit_tests.h"

/**
 * A status and its sentence.
 */
struct status_test {

  /**
   * What it is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status.
   *
   * @var enum gradient_check_status status.
   */
  enum gradient_check_status status;

  /**
   * Its sentence.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Every status, and the numbers right before and behind them, which are none.
 */
static const struct status_test status_tests[] = {
  {"the sentence for GRADIENT_CHECK_OK", GRADIENT_CHECK_OK, "The gradient is right."},
  {"the sentence for GRADIENT_CHECK_BAD_ARGUMENT", GRADIENT_CHECK_BAD_ARGUMENT, "The call is wrong: a pointer is NULL, a field of the loss isn't set, a block isn't complete, the list has no gradient, or the largest move isn't above 0 and finite."},
  {"the sentence for GRADIENT_CHECK_NOT_FINITE", GRADIENT_CHECK_NOT_FINITE, "A value or its gradient is NaN or infinite."},
  {"the sentence for GRADIENT_CHECK_TOO_LARGE", GRADIENT_CHECK_TOO_LARGE, "A moved value or the difference of two losses is infinite, or the list has more values than any memory."},
  {"the sentence for GRADIENT_CHECK_WRONG_FORM", GRADIENT_CHECK_WRONG_FORM, "The blocks of the list don't belong together: parameter_check() refuses it."},
  {"the sentence for GRADIENT_CHECK_CALLBACK_FAILED", GRADIENT_CHECK_CALLBACK_FAILED, "A loss is NaN or infinite, or the generator gave a number that isn't 0 or more and less than 1."},
  {"the sentence for GRADIENT_CHECK_WRONG_GRADIENT", GRADIENT_CHECK_WRONG_GRADIENT, "The gradient is wrong."},
  {"the sentence for GRADIENT_CHECK_NOTHING_TO_COMPARE", GRADIENT_CHECK_NOTHING_TO_COMPARE, "There is nothing to compare: no value, or only blocks without effect whose gradients are all 0."},
  {"the sentence for GRADIENT_CHECK_ZERO_GRADIENT", GRADIENT_CHECK_ZERO_GRADIENT, "The gradients of a block are all 0, and it has no mark that they have to be."},
  {"the sentence for GRADIENT_CHECK_STEP_TOO_SMALL", GRADIENT_CHECK_STEP_TOO_SMALL, "The step is too small to move a value."},
  {"the sentence for GRADIENT_CHECK_LOSS_CHANGES", GRADIENT_CHECK_LOSS_CHANGES, "The loss isn't the same for the same values: its function draws random numbers, or it changes a value or a gradient."},
  {"the sentence for the number behind them", (enum gradient_check_status)(GRADIENT_CHECK_LOSS_CHANGES + 1), "This number is no status of libgradientcheck."},
  {"the sentence for the number before them", (enum gradient_check_status)-1, "This number is no status of libgradientcheck."},
};

/** {@inheritdoc} */
size_t run_status_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(status_tests) / sizeof(status_tests[0]); i++) {
    const char *text = gradient_check_status_text(status_tests[i].status);
    failure_count += unit_test_text(status_tests[i].name, text, status_tests[i].expected);
  }
  return failure_count;
}
