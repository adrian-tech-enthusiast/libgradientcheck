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
 * @file slopes.h
 * @brief How one slope is measured, and when a loss can be used for it.
 */

#ifndef SLOPES_H
#define SLOPES_H

#include <stdbool.h>
#include "../include/gradient_check.h"

/**
 * Tell whether the slopes of a loss can be measured: its function, its formula and its step are
 * set.
 *
 * @param const struct gradient_check_loss *loss
 *   The loss, or NULL.
 *
 * @return bool
 *   true when they are, and the step is above 0 and finite. The limit isn't looked at.
 */
bool gradient_check_internal_is_loss(const struct gradient_check_loss *loss);

/**
 * Measure how the loss changes with one value, which has its own number again at the end.
 *
 * @param const struct gradient_check_loss *loss
 *   The loss. Its own limit isn't looked at.
 * @param double error_limit
 *   The limit for the error of the slope, above 0, or infinity for none. A value whose real move
 *   uses up more than half of it is refused.
 * @param double *value
 *   The value, which is finite.
 * @param double *slope_out
 *   Receives the slope, on success only.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, _STEP_TOO_SMALL, _CALLBACK_FAILED, _LOSS_CHANGES or _TOO_LARGE.
 */
enum gradient_check_status gradient_check_internal_measure_slope(const struct gradient_check_loss *loss, double error_limit, double *value, double *slope_out);

/**
 * Calculate the loss for the values as they are.
 *
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param double *number_out
 *   Receives the loss, on success only.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK or _CALLBACK_FAILED.
 */
enum gradient_check_status gradient_check_internal_calculate(const struct gradient_check_loss *loss, double *number_out);

/**
 * Calculate the loss once more, and compare it with the one from before.
 *
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param double number_before
 *   What gradient_check_internal_calculate() gave for the same values.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, _CALLBACK_FAILED or _LOSS_CHANGES.
 */
enum gradient_check_status gradient_check_internal_calculate_again(const struct gradient_check_loss *loss, double number_before);

#endif // SLOPES_H
