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
 * @file gradient_check_status_codes.h
 * @brief Everything that a call of this library can answer, and a sentence for each answer.
 */

#ifndef GRADIENT_CHECK_STATUS_CODES_H
#define GRADIENT_CHECK_STATUS_CODES_H

/**
 * How a check ended. The gradient was compared for GRADIENT_CHECK_OK and
 * GRADIENT_CHECK_WRONG_GRADIENT. Each other status is a refusal: nothing is known about the
 * gradient, and the result has no numbers. gradient_check_move_values() compares nothing, and gives
 * GRADIENT_CHECK_OK when it has moved each value.
 */
enum gradient_check_status {

  /**
   * Each value was compared, and the gradient is right.
   */
  GRADIENT_CHECK_OK = 0,

  /**
   * The call is wrong: a pointer is NULL, a field of the loss isn't set, a block isn't complete,
   * the list has no gradient, or the largest move isn't above 0 and finite.
   */
  GRADIENT_CHECK_BAD_ARGUMENT = 1,

  /**
   * A value or its gradient is NaN or infinite.
   */
  GRADIENT_CHECK_NOT_FINITE = 2,

  /**
   * A moved value or the difference of two losses is infinite, or the list has more values than any
   * memory.
   */
  GRADIENT_CHECK_TOO_LARGE = 3,

  /**
   * The blocks of the list don't belong together: parameter_check() refuses it.
   */
  GRADIENT_CHECK_WRONG_FORM = 4,

  /**
   * A loss is NaN or infinite, or the generator gave a number that isn't in [0, 1).
   */
  GRADIENT_CHECK_CALLBACK_FAILED = 5,

  /**
   * Each value was compared, and the gradient is wrong: the result names the place.
   */
  GRADIENT_CHECK_WRONG_GRADIENT = 6,

  /**
   * There is no value, or only blocks without effect whose gradients are all 0.
   */
  GRADIENT_CHECK_NOTHING_TO_COMPARE = 7,

  /**
   * The gradients of a block are all 0, and it has no mark that they have to be. Its backward pass
   * was probably forgotten.
   */
  GRADIENT_CHECK_ZERO_GRADIENT = 8,

  /**
   * A value is so large that the step doesn't move it, or moves it by another distance. Nothing is
   * known about the gradient then.
   */
  GRADIENT_CHECK_STEP_TOO_SMALL = 9,

  /**
   * The loss isn't the same for the same values: its function draws random numbers, or it changes a
   * value or a gradient. Give it the same draws each time, a training the learning rate 0, and the
   * check a copy of the gradient.
   */
  GRADIENT_CHECK_LOSS_CHANGES = 10,
};

/**
 * Give the sentence for a status, for a message of the program.
 *
 * @param enum gradient_check_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English and with its point. It stays as long as the program. A number that
 *   is no status has a sentence too, so the answer is never NULL.
 */
const char* gradient_check_status_text(enum gradient_check_status status);

#endif // GRADIENT_CHECK_STATUS_CODES_H
