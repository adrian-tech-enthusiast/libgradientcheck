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
 * @file move_unit_tests.h
 * @brief The unit tests of gradient_check_move_values().
 */

#ifndef MOVE_UNIT_TESTS_H
#define MOVE_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the unit tests of gradient_check_move_values().
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_move_unit_tests(void);

#endif // MOVE_UNIT_TESTS_H
