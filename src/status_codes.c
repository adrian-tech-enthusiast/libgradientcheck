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
 * @file status_codes.c
 * @brief The sentence for each answer.
 */

#include "../include/gradient_check_status_codes.h"

/** {@inheritdoc} */
const char* gradient_check_status_text(enum gradient_check_status status) {
  switch (status) {
    case GRADIENT_CHECK_OK:
      return "The gradient is right.";
    case GRADIENT_CHECK_BAD_ARGUMENT:
      return "The call is wrong: a pointer is NULL, a field of the loss isn't set, a block isn't complete, the list has no gradient, or the largest move isn't above 0 and finite.";
    case GRADIENT_CHECK_NOT_FINITE:
      return "A value or its gradient is NaN or infinite.";
    case GRADIENT_CHECK_TOO_LARGE:
      return "A moved value or the difference of two losses is infinite, or the list has more values than any memory.";
    case GRADIENT_CHECK_WRONG_FORM:
      return "The blocks of the list don't belong together: parameter_check() refuses it.";
    case GRADIENT_CHECK_CALLBACK_FAILED:
      return "A loss is NaN or infinite, or the generator gave a number that isn't 0 or more and less than 1.";
    case GRADIENT_CHECK_WRONG_GRADIENT:
      return "The gradient is wrong.";
    case GRADIENT_CHECK_NOTHING_TO_COMPARE:
      return "There is nothing to compare: no value, or only blocks without effect whose gradients are all 0.";
    case GRADIENT_CHECK_ZERO_GRADIENT:
      return "The gradients of a block are all 0, and it has no mark that they have to be.";
    case GRADIENT_CHECK_STEP_TOO_SMALL:
      return "The step is too small to move a value.";
    case GRADIENT_CHECK_LOSS_CHANGES:
      return "The loss isn't the same for the same values: its function draws random numbers, or it changes a value or a gradient.";
    default:
      return "This number is no status of libgradientcheck.";
  }
}
