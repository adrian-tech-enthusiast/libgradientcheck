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
 * @file move.c
 * @brief Move the values of a model a little, so that each of its gradients can be checked.
 */

#include <math.h>
#include <stddef.h>
#include <num_array.h>
#include <num_check.h>
#include <parameter.h>
#include "../include/gradient_check.h"
#include "list_form.h"

/**
 * Look at the values of a block, before any of them is moved.
 *
 * @param const struct parameter_block *block
 *   The block.
 * @param double largest_move
 *   The largest move, above 0 and finite.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, _NOT_FINITE for a value, or _TOO_LARGE for one that a move could make
 *   infinite.
 */
static enum gradient_check_status check_values(const struct parameter_block *block, double largest_move) {
  if (!num_are_finite(block->values, block->count)) {
    return GRADIENT_CHECK_NOT_FINITE;
  }
  double largest_value = num_largest_magnitude(block->values, block->count);
  return isfinite(largest_value + largest_move) ? GRADIENT_CHECK_OK : GRADIENT_CHECK_TOO_LARGE;
}

/**
 * Move each value of a block.
 *
 * @param const struct parameter_block *block
 *   The block.
 * @param gradient_check_uniform_function uniform
 *   The generator.
 * @param void *context
 *   What the generator gets.
 * @param double largest_move
 *   The largest move.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK or _CALLBACK_FAILED.
 */
static enum gradient_check_status move_block(const struct parameter_block *block, gradient_check_uniform_function uniform, void *context, double largest_move) {
  for (size_t i = 0; i < block->count; i++) {
    double number = uniform(context);
    if (!num_is_probability_below_one(number)) {
      return GRADIENT_CHECK_CALLBACK_FAILED;
    }
    block->values[i] += largest_move * ((2.0 * number) - 1.0);
  }
  return GRADIENT_CHECK_OK;
}

/** {@inheritdoc} */
enum gradient_check_status gradient_check_move_values(const struct parameter_block *blocks, size_t block_count, gradient_check_uniform_function uniform, void *context, double largest_move) {
  if (blocks == NULL || uniform == NULL || !num_is_finite_positive(largest_move)) {
    return GRADIENT_CHECK_BAD_ARGUMENT;
  }
  enum gradient_check_status status = gradient_check_internal_check_form(blocks, block_count);
  for (size_t i = 0; i < block_count && status == GRADIENT_CHECK_OK; i++) {
    status = check_values(&blocks[i], largest_move);
  }
  for (size_t i = 0; i < block_count && status == GRADIENT_CHECK_OK; i++) {
    status = move_block(&blocks[i], uniform, context, largest_move);
  }
  return status;
}
