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
 * @file slopes.c
 * @brief Measure how a loss changes with a value, from two losses or from four.
 *
 * @see https://dlmf.nist.gov/3.4#i
 *   NIST Digital Library of Mathematical Functions, formulas 3.4.6 and 3.4.9 with t = 0.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <num_check.h>
#include "../include/gradient_check.h"
#include "slopes.h"

/**
 * How far the real move of a value may be from the step, as a part of the step, when the limit for
 * the error allows more.
 */
#define LARGEST_MOVE_ERROR 0.01

/** {@inheritdoc} */
bool gradient_check_internal_is_loss(const struct gradient_check_loss *loss) {
  if (loss == NULL || loss->calculate == NULL) {
    return false;
  }
  bool has_formula = (loss->formula == GRADIENT_CHECK_TWO_LOSSES || loss->formula == GRADIENT_CHECK_FOUR_LOSSES);
  return has_formula && num_is_finite_positive(loss->step);
}

/** {@inheritdoc} */
enum gradient_check_status gradient_check_internal_calculate(const struct gradient_check_loss *loss, double *number_out) {
  double number = loss->calculate(loss->context);
  if (!isfinite(number)) {
    return GRADIENT_CHECK_CALLBACK_FAILED;
  }
  *number_out = number;
  return GRADIENT_CHECK_OK;
}

/** {@inheritdoc} */
enum gradient_check_status gradient_check_internal_calculate_again(const struct gradient_check_loss *loss, double number_before) {
  double number = 0.0;
  enum gradient_check_status status = gradient_check_internal_calculate(loss, &number);
  if (status != GRADIENT_CHECK_OK) {
    return status;
  }
  return (number == number_before) ? GRADIENT_CHECK_OK : GRADIENT_CHECK_LOSS_CHANGES;
}

/**
 * Tell whether a step moves a number by its own length, as far as the digits of the number allow.
 *
 * @param double number
 *   The number.
 * @param double step
 *   The step, above 0 or below it.
 * @param double largest_error
 *   How much longer or shorter the real move may be, as a part of the step.
 *
 * @return bool
 *   true when the real move is as long as that. A step that moves nothing gives the same loss each
 *   time, and that would look like a slope of 0.
 */
static bool is_moved_by(double number, double step, double largest_error) {
  double moved_number = number + step;
  double move = moved_number - number;
  return fabs(move - step) <= largest_error * fabs(step);
}

/**
 * Calculate the loss on both sides of a value, and take the difference.
 *
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param double *value
 *   The value. It is left on the lower side.
 * @param double number
 *   Its own number.
 * @param double distance
 *   How far each side is away. Both sides are finite.
 * @param double *difference_out
 *   Receives the upper loss minus the lower one, on success only.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, _CALLBACK_FAILED or _LOSS_CHANGES.
 */
static enum gradient_check_status measure_difference(const struct gradient_check_loss *loss, double *value, double number, double distance, double *difference_out) {
  const double numbers[2] = {number + distance, number - distance};
  double losses[2];
  for (size_t i = 0; i < 2; i++) {
    *value = numbers[i];
    enum gradient_check_status status = gradient_check_internal_calculate(loss, &losses[i]);
    if (status != GRADIENT_CHECK_OK) {
      return status;
    }
    if (*value != numbers[i]) {
      return GRADIENT_CHECK_LOSS_CHANGES;
    }
  }
  *difference_out = losses[0] - losses[1];
  return GRADIENT_CHECK_OK;
}

/**
 * Tell whether a value can be moved by a step to both sides.
 *
 * @param double number
 *   The number of the value.
 * @param double step
 *   The step.
 * @param double largest_error
 *   How much longer or shorter each real move may be, as a part of the step.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, _TOO_LARGE or _STEP_TOO_SMALL.
 */
static enum gradient_check_status check_move(double number, double step, double largest_error) {
  if (!isfinite(number + step) || !isfinite(number - step)) {
    return GRADIENT_CHECK_TOO_LARGE;
  }
  bool can_move = is_moved_by(number, step, largest_error) && is_moved_by(number, -step, largest_error);
  return can_move ? GRADIENT_CHECK_OK : GRADIENT_CHECK_STEP_TOO_SMALL;
}

/**
 * Tell whether a value can be moved by each step of a formula.
 *
 * A step is a number that the value is moved by, and the value has only so many digits. So the
 * real move is a little longer or shorter than the step, and the slope is wrong by the same part,
 * however right the gradient is. That part has to be small beside the limit for the error: half of
 * it leaves the other half to the formula and to the rounding errors of the loss.
 *
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param double error_limit
 *   The limit for the error of the slope, above 0.
 * @param double number
 *   The number of the value.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, _TOO_LARGE or _STEP_TOO_SMALL.
 */
static enum gradient_check_status check_moves(const struct gradient_check_loss *loss, double error_limit, double number) {
  double largest_error = fmin(LARGEST_MOVE_ERROR, 0.5 * error_limit);
  enum gradient_check_status status = check_move(number, loss->step, largest_error);
  if (status == GRADIENT_CHECK_OK && loss->formula == GRADIENT_CHECK_FOUR_LOSSES) {
    status = check_move(number, 2.0 * loss->step, largest_error);
  }
  return status;
}

/**
 * Measure the slope at a value, which is left somewhere near its own number.
 *
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param double error_limit
 *   The limit for the error of the slope, above 0.
 * @param double *value
 *   The value.
 * @param double *slope_out
 *   Receives the slope, on success only.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, _STEP_TOO_SMALL, _CALLBACK_FAILED, _LOSS_CHANGES or _TOO_LARGE.
 */
static enum gradient_check_status measure_slope(const struct gradient_check_loss *loss, double error_limit, double *value, double *slope_out) {
  double number = *value;
  double step = loss->step;
  double near_difference = 0.0;
  double far_difference = 0.0;
  bool has_four_losses = (loss->formula == GRADIENT_CHECK_FOUR_LOSSES);
  enum gradient_check_status status = check_moves(loss, error_limit, number);
  if (status == GRADIENT_CHECK_OK) {
    status = measure_difference(loss, value, number, step, &near_difference);
  }
  if (status == GRADIENT_CHECK_OK && has_four_losses) {
    status = measure_difference(loss, value, number, 2.0 * step, &far_difference);
  }
  if (status != GRADIENT_CHECK_OK) {
    return status;
  }

  // With four losses, the error with the second power of the step falls out of the sum.
  double slope = has_four_losses ? ((8.0 * near_difference) - far_difference) / (12.0 * step) : near_difference / (2.0 * step);
  if (!isfinite(slope)) {
    return GRADIENT_CHECK_TOO_LARGE;
  }
  *slope_out = slope;
  return GRADIENT_CHECK_OK;
}

/** {@inheritdoc} */
enum gradient_check_status gradient_check_internal_measure_slope(const struct gradient_check_loss *loss, double error_limit, double *value, double *slope_out) {
  double number = *value;
  enum gradient_check_status status = measure_slope(loss, error_limit, value, slope_out);
  *value = number;
  return status;
}

/** {@inheritdoc} */
double gradient_check_measure_slope(const struct gradient_check_loss *loss, double *value) {
  if (!gradient_check_internal_is_loss(loss) || value == NULL) {
    return (double)NAN;
  }
  double number_before = 0.0;
  double slope = 0.0;
  enum gradient_check_status status = gradient_check_internal_calculate(loss, &number_before);
  if (status == GRADIENT_CHECK_OK) {
    // Nothing is compared here, so no limit says how exact the slope has to be.
    status = gradient_check_internal_measure_slope(loss, HUGE_VAL, value, &slope);
  }
  if (status == GRADIENT_CHECK_OK) {
    status = gradient_check_internal_calculate_again(loss, number_before);
  }
  return (status == GRADIENT_CHECK_OK) ? slope : (double)NAN;
}
