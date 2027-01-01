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
 * @file list_form.c
 * @brief Whether the blocks of a list belong together.
 */

#include <stddef.h>
#include <parameter.h>
#include "../include/gradient_check.h"
#include "list_form.h"

/** {@inheritdoc} */
enum gradient_check_status gradient_check_internal_check_form(const struct parameter_block *blocks, size_t block_count) {
  if (block_count == 0) {
    return GRADIENT_CHECK_NOTHING_TO_COMPARE;
  }
  switch (parameter_check(blocks, block_count)) {
    case PARAMETER_OK:
      return GRADIENT_CHECK_OK;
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
