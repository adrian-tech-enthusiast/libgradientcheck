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
 * @file test_plane.h
 * @brief A loss whose slopes are known exactly, and the mistakes that a loss can make.
 *
 * The loss is the sum of each value times a factor of its own, so its slopes are the factors. All
 * numbers have few digits, so nothing is rounded: a right gradient has the error 0, and the error
 * of a wrong one can be calculated by hand.
 */

#ifndef TEST_PLANE_H
#define TEST_PLANE_H

#include <stddef.h>
#include <parameter.h>
#include "../include/gradient_check.h"

/**
 * How many values the plane has: 2 in the first block, 2 in the second one, and 1 in the last one,
 * which has the factor 0.
 */
#define PLANE_VALUES 5

/**
 * How many blocks the plane has.
 */
#define PLANE_BLOCKS 3

/**
 * A step that is a power of two, so a moved value has no rounding error.
 */
#define PLANE_STEP 0x1p-10

/**
 * What the loss does wrong.
 */
enum plane_mistake {

  /**
   * Nothing.
   */
  PLANE_MISTAKE_NONE,

  /**
   * It is NaN, from one call on.
   */
  PLANE_MISTAKE_NAN,

  /**
   * It is infinite, from one call on.
   */
  PLANE_MISTAKE_INFINITE,

  /**
   * It changes the first value, in one call only.
   */
  PLANE_MISTAKE_MOVES_VALUE,

  /**
   * It changes the last value of the second block, in one call only.
   */
  PLANE_MISTAKE_MOVES_LATER_VALUE,

  /**
   * It changes the gradient of the first value, in one call only.
   */
  PLANE_MISTAKE_MOVES_GRADIENT,

  /**
   * It is another number in every call.
   */
  PLANE_MISTAKE_RANDOM,

  /**
   * It moves a value along its gradient in every call, as a training does.
   */
  PLANE_MISTAKE_LEARNS,
};

/**
 * The values, their factors, and a gradient that a test may change.
 */
struct test_plane {

  /**
   * The values.
   *
   * @var double values[PLANE_VALUES].
   */
  double values[PLANE_VALUES];

  /**
   * The gradient: the factors, until a test changes it.
   *
   * @var double gradient[PLANE_VALUES].
   */
  double gradient[PLANE_VALUES];

  /**
   * The list with the three blocks: first, second and flat.
   *
   * @var struct parameter_block blocks[PLANE_BLOCKS].
   */
  struct parameter_block blocks[PLANE_BLOCKS];

  /**
   * How often the loss was calculated.
   *
   * @var size_t call_count.
   */
  size_t call_count;

  /**
   * The mistake of the loss.
   *
   * @var enum plane_mistake mistake.
   */
  enum plane_mistake mistake;

  /**
   * The call with the mistake, or the first one. The count begins with 0.
   *
   * @var size_t wrong_call.
   */
  size_t wrong_call;
};

/**
 * Give a plane its values, its right gradient and its list, and a loss without a mistake.
 *
 * @param struct test_plane *plane
 *   The plane.
 */
void start_plane(struct test_plane *plane);

/**
 * Calculate the loss of a plane, with its mistake.
 *
 * @param void *context
 *   The struct test_plane.
 *
 * @return double
 *   The loss.
 */
double calculate_plane(void *context);

/**
 * Give a loss for a plane, with the step PLANE_STEP and the limit 1e-6.
 *
 * @param struct test_plane *plane
 *   The plane.
 * @param enum gradient_check_formula formula
 *   How many losses give a slope.
 *
 * @return struct gradient_check_loss
 *   The loss.
 */
struct gradient_check_loss loss_of_plane(struct test_plane *plane, enum gradient_check_formula formula);

/**
 * Check that a result says what it has to say after a refusal: no number, and no place but that of
 * the refused block.
 *
 * @param const struct gradient_check_result *result
 *   The result.
 * @param size_t refused_block
 *   The place of the block that has to stand there, or SIZE_MAX.
 * @param const char *name
 *   The case, for the line of the check.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t check_refused_result(const struct gradient_check_result *result, size_t refused_block, const char *name);

#endif // TEST_PLANE_H
