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
 * @file compare.c
 * @brief Compare the gradient of a model with the slopes of its loss, block by block.
 */

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <num_array.h>
#include <num_check.h>
#include "../include/gradient_check.h"
#include "slopes.h"

/**
 * What is said when nothing was compared.
 */
static const struct gradient_check_result no_result = {
  .largest_error = NAN,
  .value_count = 0,
  .block = SIZE_MAX,
  .place = SIZE_MAX,
  .gradient = NAN,
  .slope = NAN,
  .refused_block = SIZE_MAX,
};

/**
 * Check that the blocks of a list belong together, and that they have a gradient.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, _NOTHING_TO_COMPARE, _BAD_ARGUMENT, _WRONG_FORM or _TOO_LARGE.
 */
static enum gradient_check_status check_form(const struct parameter_block *blocks, size_t block_count) {
  if (block_count == 0) {
    return GRADIENT_CHECK_NOTHING_TO_COMPARE;
  }
  switch (parameter_check(blocks, block_count)) {
    case PARAMETER_OK:
      return (blocks[0].gradient == NULL) ? GRADIENT_CHECK_BAD_ARGUMENT : GRADIENT_CHECK_OK;
    case PARAMETER_TOO_LARGE:
      return GRADIENT_CHECK_TOO_LARGE;
    case PARAMETER_WRONG_FORM:
      return GRADIENT_CHECK_WRONG_FORM;
    case PARAMETER_BAD_ARGUMENT:
    case PARAMETER_NOT_FINITE:
    default:
      return GRADIENT_CHECK_BAD_ARGUMENT;
  }
}

/**
 * Look at the numbers of each block, before any loss is calculated.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 * @param double *largest_out
 *   Receives the size of the largest gradient of all.
 * @param size_t *refused_out
 *   Receives the place of the block that was refused, when one was.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, _NOT_FINITE, _ZERO_GRADIENT or _NOTHING_TO_COMPARE.
 */
static enum gradient_check_status check_numbers(const struct parameter_block *blocks, size_t block_count, double *largest_out, size_t *refused_out) {
  double largest = 0.0;
  for (size_t i = 0; i < block_count; i++) {
    const struct parameter_block *block = &blocks[i];
    if (!num_are_finite(block->values, block->count) || !num_are_finite(block->gradient, block->count)) {
      *refused_out = i;
      return GRADIENT_CHECK_NOT_FINITE;
    }
    double size = num_largest_magnitude(block->gradient, block->count);
    if (size == 0.0 && !block->is_without_effect) {
      *refused_out = i;
      return GRADIENT_CHECK_ZERO_GRADIENT;
    }
    largest = fmax(largest, size);
  }
  *largest_out = largest;
  return (largest == 0.0) ? GRADIENT_CHECK_NOTHING_TO_COMPARE : GRADIENT_CHECK_OK;
}

/**
 * Measure the slope for one value of a block.
 *
 * @param const struct parameter_block *block
 *   The block.
 * @param size_t place
 *   The place of the value.
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param double *slope_out
 *   Receives the slope, on success only.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, or why it can't be measured. _LOSS_CHANGES also when the loss has changed
 *   the gradient of the value.
 */
static enum gradient_check_status measure_value(const struct parameter_block *block, size_t place, const struct gradient_check_loss *loss, double *slope_out) {
  double gradient = block->gradient[place];
  enum gradient_check_status status = gradient_check_internal_measure_slope(loss, loss->error_limit, &block->values[place], slope_out);
  if (status == GRADIENT_CHECK_OK && block->gradient[place] != gradient) {
    return GRADIENT_CHECK_LOSS_CHANGES;
  }
  return status;
}

/**
 * Give the larger one of a size and the size of a number.
 *
 * @param double size
 *   The size, at least 0.
 * @param double number
 *   The number, of any sign.
 *
 * @return double
 *   The larger size.
 */
static double larger_size(double size, double number) {
  double number_size = fabs(number);
  return fmax(size, number_size);
}

/**
 * Compare one block.
 *
 * @param const struct parameter_block *block
 *   The block.
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param double largest_gradient
 *   The largest gradient of the list, for a block without effect.
 * @param struct gradient_check_result *found_out
 *   Receives the error, the place, the gradient and the slope.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, or why a slope can't be measured.
 */
static enum gradient_check_status compare_block(const struct parameter_block *block, const struct gradient_check_loss *loss, double largest_gradient, struct gradient_check_result *found_out) {
  double largest_difference = -1.0;
  double largest_number = 0.0;
  for (size_t i = 0; i < block->count; i++) {
    double gradient = block->gradient[i];
    double slope = 0.0;
    enum gradient_check_status status = measure_value(block, i, loss, &slope);
    if (status != GRADIENT_CHECK_OK) {
      return status;
    }
    double difference = fabs(slope - gradient);
    if (difference > largest_difference) {
      largest_difference = difference;
      found_out->place = i;
      found_out->gradient = gradient;
      found_out->slope = slope;
    }
    largest_number = larger_size(largest_number, slope);
    largest_number = larger_size(largest_number, gradient);
  }
  double scale = block->is_without_effect ? largest_gradient : largest_number;
  found_out->largest_error = largest_difference / scale;
  return GRADIENT_CHECK_OK;
}

/**
 * Compare each block, and keep the one with the largest error.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param double largest_gradient
 *   The largest gradient of the list, for a block without effect.
 * @param struct gradient_check_result *result_out
 *   Receives what was found. After a refusal, only the place of the refused block is written.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, or why a slope can't be measured.
 */
static enum gradient_check_status compare_blocks(const struct parameter_block *blocks, size_t block_count, const struct gradient_check_loss *loss, double largest_gradient, struct gradient_check_result *result_out) {
  struct gradient_check_result worst = no_result;
  size_t value_count = 0;
  for (size_t i = 0; i < block_count; i++) {
    struct gradient_check_result found = no_result;
    enum gradient_check_status status = compare_block(&blocks[i], loss, largest_gradient, &found);
    if (status != GRADIENT_CHECK_OK) {
      result_out->refused_block = i;
      return status;
    }
    value_count += blocks[i].count;
    if (i == 0 || found.largest_error > worst.largest_error) {
      worst = found;
      worst.block = i;
    }
  }
  worst.value_count = value_count;
  *result_out = worst;
  return GRADIENT_CHECK_OK;
}

/**
 * Compare a list whose form is right: its numbers first, and then its slopes, with one more loss
 * before them and one behind.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param struct gradient_check_result *found_out
 *   Receives what was found, or the place of the refused block.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK when everything was compared, or the refusal.
 */
static enum gradient_check_status compare_list(const struct parameter_block *blocks, size_t block_count, const struct gradient_check_loss *loss, struct gradient_check_result *found_out) {
  double largest_gradient = 0.0;
  double number_before = 0.0;
  enum gradient_check_status status = check_numbers(blocks, block_count, &largest_gradient, &found_out->refused_block);
  if (status == GRADIENT_CHECK_OK) {
    status = gradient_check_internal_calculate(loss, &number_before);
  }
  if (status == GRADIENT_CHECK_OK) {
    status = compare_blocks(blocks, block_count, loss, largest_gradient, found_out);
  }
  if (status == GRADIENT_CHECK_OK) {
    status = gradient_check_internal_calculate_again(loss, number_before);
  }
  return status;
}

/** {@inheritdoc} */
enum gradient_check_status gradient_check_list(const struct parameter_block *blocks, size_t block_count, const struct gradient_check_loss *loss, struct gradient_check_result *result_out) {
  if (result_out == NULL) {
    return GRADIENT_CHECK_BAD_ARGUMENT;
  }
  *result_out = no_result;
  if (blocks == NULL || !gradient_check_internal_is_loss(loss) || !num_is_finite_positive(loss->error_limit)) {
    return GRADIENT_CHECK_BAD_ARGUMENT;
  }
  enum gradient_check_status status = check_form(blocks, block_count);
  if (status != GRADIENT_CHECK_OK) {
    return status;
  }
  struct gradient_check_result found = no_result;
  status = compare_list(blocks, block_count, loss, &found);
  if (status != GRADIENT_CHECK_OK) {
    result_out->refused_block = found.refused_block;
    return status;
  }
  *result_out = found;
  return (found.largest_error < loss->error_limit) ? GRADIENT_CHECK_OK : GRADIENT_CHECK_WRONG_GRADIENT;
}

/** {@inheritdoc} */
enum gradient_check_status gradient_check_block(const struct parameter_block *block, const struct gradient_check_loss *loss, struct gradient_check_result *result_out) {
  static const char default_name[] = "block";
  if (block == NULL) {
    return gradient_check_list(NULL, 1, loss, result_out);
  }
  struct parameter_block named_block = *block;
  if (named_block.name[0] == '\0') {
    // A list needs a name for each block, to tell them apart. A single one has nothing beside it.
    memcpy(named_block.name, default_name, sizeof(default_name));
  }
  return gradient_check_list(&named_block, 1, loss, result_out);
}
