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
 * @file list_form.h
 * @brief Whether the blocks of a list belong together.
 */

#ifndef LIST_FORM_H
#define LIST_FORM_H

#include <stddef.h>
#include <parameter.h>
#include "../include/gradient_check.h"

/**
 * Check that a list has blocks, and that they belong together. No value is looked at.
 *
 * @param const struct parameter_block *blocks
 *   The list.
 * @param size_t block_count
 *   How many blocks it has.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK, also for a list without a gradient. _NOTHING_TO_COMPARE, _BAD_ARGUMENT,
 *   _WRONG_FORM or _TOO_LARGE.
 */
enum gradient_check_status gradient_check_internal_check_form(const struct parameter_block *blocks, size_t block_count);

#endif // LIST_FORM_H
