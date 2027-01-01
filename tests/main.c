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
 * @file main.c
 * @brief Run every unit test of libgradientcheck.
 */

#include <stddef.h>
#include <test.h>
#include "compare_unit_tests.h"
#include "move_unit_tests.h"
#include "network_unit_tests.h"
#include "refusal_unit_tests.h"
#include "slope_unit_tests.h"
#include "status_unit_tests.h"

/**
 * Run every group of tests.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"the slope at one value", run_slope_unit_tests, NULL},
    {"right and wrong gradients", run_compare_unit_tests, NULL},
    {"the gradient of a small network", run_network_unit_tests, NULL},
    {"what is refused", run_refusal_unit_tests, NULL},
    {"small random moves of the values", run_move_unit_tests, NULL},
    {"the sentences for the statuses", run_status_unit_tests, NULL},
  };
  return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
