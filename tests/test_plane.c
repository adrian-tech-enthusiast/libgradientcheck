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
 * @file test_plane.c
 * @brief A loss whose slopes are known exactly, and the mistakes that a loss can make.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <parameter.h>
#include <test.h>
#include "../include/gradient_check.h"
#include "test_plane.h"

/**
 * The factor of each value, and so its slope.
 */
static const double factors[PLANE_VALUES] = {3.0, -2.0, 0.5, 4.0, 0.0};

/** {@inheritdoc} */
void start_plane(struct test_plane *plane) {
  static const double values[PLANE_VALUES] = {0.25, -1.5, 2.0, 0.125, -0.75};
  memcpy(plane->values, values, sizeof(values));
  memcpy(plane->gradient, factors, sizeof(factors));
  plane->blocks[0] = (struct parameter_block){.name = "first", .values = plane->values, .gradient = plane->gradient, .count = 2};
  plane->blocks[1] = (struct parameter_block){.name = "second", .values = plane->values + 2, .gradient = plane->gradient + 2, .count = 2};
  plane->blocks[2] = (struct parameter_block){.name = "flat", .values = plane->values + 4, .gradient = plane->gradient + 4, .count = 1, .is_without_effect = true};
  plane->call_count = 0;
  plane->mistake = PLANE_MISTAKE_NONE;
  plane->wrong_call = 0;
}

/**
 * Do what the loss of a plane mustn't do.
 *
 * @param struct test_plane *plane
 *   The plane.
 * @param size_t call
 *   The number of the call.
 */
static void make_mistake(struct test_plane *plane, size_t call) {
  if (plane->mistake == PLANE_MISTAKE_LEARNS) {
    plane->values[3] -= 0.25 * factors[3];
  }
  if (call != plane->wrong_call) {
    return;
  }
  if (plane->mistake == PLANE_MISTAKE_MOVES_VALUE) {
    plane->values[0] += 1.0;
  }
  if (plane->mistake == PLANE_MISTAKE_MOVES_LATER_VALUE) {
    plane->values[3] += 1.0;
  }
  if (plane->mistake == PLANE_MISTAKE_MOVES_GRADIENT) {
    plane->gradient[0] += 1.0;
  }
}

/** {@inheritdoc} */
double calculate_plane(void *context) {
  struct test_plane *plane = context;
  size_t call = plane->call_count;
  plane->call_count++;
  make_mistake(plane, call);
  if (plane->mistake == PLANE_MISTAKE_NAN && call >= plane->wrong_call) {
    return (double)NAN;
  }
  if (plane->mistake == PLANE_MISTAKE_INFINITE && call >= plane->wrong_call) {
    return -HUGE_VAL;
  }
  double sum = (plane->mistake == PLANE_MISTAKE_RANDOM) ? (double)call : 0.0;
  for (size_t i = 0; i < PLANE_VALUES; i++) {
    sum += factors[i] * plane->values[i];
  }
  return sum;
}

/** {@inheritdoc} */
struct gradient_check_loss loss_of_plane(struct test_plane *plane, enum gradient_check_formula formula) {
  return (struct gradient_check_loss){
    .calculate = calculate_plane,
    .context = plane,
    .formula = formula,
    .step = PLANE_STEP,
    .error_limit = 1e-6,
  };
}

/** {@inheritdoc} */
size_t check_refused_result(const struct gradient_check_result *result, size_t refused_block, const char *name) {
  bool has_no_number = isnan(result->largest_error) && isnan(result->gradient) && isnan(result->slope);
  bool has_no_place = (result->value_count == 0 && result->block == SIZE_MAX && result->place == SIZE_MAX);
  size_t failures = unit_test_report("the result has no number and no place after", name, has_no_number && has_no_place);
  return failures + unit_test_report("the result names the refused block, if there is one, after", name, result->refused_block == refused_block);
}
