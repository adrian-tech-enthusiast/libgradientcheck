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
 * @file network_unit_tests.c
 * @brief The unit tests of a check of a small network, with the steps and the errors that the
 * header names.
 */

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <parameter.h>
#include <test.h>
#include "../include/gradient_check.h"
#include "network_unit_tests.h"

/**
 * How many inputs the network has.
 */
#define INPUTS 2

/**
 * How many hidden units it has.
 */
#define UNITS 3

/**
 * How many examples there are.
 */
#define EXAMPLES 4

/**
 * How many blocks it has.
 */
#define NETWORK_BLOCKS 4

/**
 * A network with one hidden layer: v * tanh(W * x + b) + c. Its loss is half the mean squared
 * error.
 */
struct network {

  /**
   * The weight of each input for each hidden unit.
   *
   * @var double weights[UNITS][INPUTS].
   */
  double weights[UNITS][INPUTS];

  /**
   * The bias of each hidden unit.
   *
   * @var double biases[UNITS].
   */
  double biases[UNITS];

  /**
   * The weight of each hidden unit for the output.
   *
   * @var double output_weights[UNITS].
   */
  double output_weights[UNITS];

  /**
   * The bias of the output.
   *
   * @var double output_bias.
   */
  double output_bias;

  /**
   * The gradient of weights.
   *
   * @var double d_weights[UNITS][INPUTS].
   */
  double d_weights[UNITS][INPUTS];

  /**
   * The gradient of biases.
   *
   * @var double d_biases[UNITS].
   */
  double d_biases[UNITS];

  /**
   * The gradient of output_weights.
   *
   * @var double d_output_weights[UNITS].
   */
  double d_output_weights[UNITS];

  /**
   * The gradient of output_bias.
   *
   * @var double d_output_bias.
   */
  double d_output_bias;
};

/**
 * The inputs of each example.
 */
static const double inputs[EXAMPLES][INPUTS] = {{0.5, -1.0}, {1.5, 0.25}, {-0.75, 0.5}, {0.1, 2.0}};

/**
 * The output that the network has to give for each example.
 */
static const double targets[EXAMPLES] = {0.3, -0.8, 1.1, 0.4};

/**
 * Calculate the input of a hidden unit, before the tanh.
 *
 * @param const struct network *network
 *   The network.
 * @param size_t unit
 *   The unit.
 * @param const double *input
 *   The inputs of the example.
 *
 * @return double
 *   Its input.
 */
static double unit_input(const struct network *network, size_t unit, const double *input) {
  double sum = network->biases[unit];
  for (size_t i = 0; i < INPUTS; i++) {
    sum += network->weights[unit][i] * input[i];
  }
  return sum;
}

/**
 * Run an example through the network.
 *
 * @param const struct network *network
 *   The network.
 * @param size_t example
 *   The example.
 * @param double *hidden_out
 *   Receives the output of each hidden unit.
 *
 * @return double
 *   The output minus the target.
 */
static double run_example(const struct network *network, size_t example, double *hidden_out) {
  double sum = network->output_bias - targets[example];
  for (size_t i = 0; i < UNITS; i++) {
    double number = unit_input(network, i, inputs[example]);
    hidden_out[i] = tanh(number);
    sum += network->output_weights[i] * hidden_out[i];
  }
  return sum;
}

/**
 * Calculate the loss of the network.
 *
 * @param void *context
 *   The network.
 *
 * @return double
 *   Half the mean squared error.
 */
static double calculate_network(void *context) {
  const struct network *network = context;
  double sum = 0.0;
  for (size_t i = 0; i < EXAMPLES; i++) {
    double hidden[UNITS];
    double error = run_example(network, i, hidden);
    sum += 0.5 * error * error;
  }
  return sum / EXAMPLES;
}

/**
 * Calculate the gradient of the network.
 *
 * @param struct network *network
 *   The network. Its gradient is 0 before.
 */
static void run_backward(struct network *network) {
  for (size_t i = 0; i < EXAMPLES; i++) {
    double hidden[UNITS];
    double d_output = run_example(network, i, hidden) / EXAMPLES;
    network->d_output_bias += d_output;
    for (size_t j = 0; j < UNITS; j++) {
      double d_input = d_output * network->output_weights[j] * (1.0 - (hidden[j] * hidden[j]));
      network->d_output_weights[j] += d_output * hidden[j];
      network->d_biases[j] += d_input;
      for (size_t k = 0; k < INPUTS; k++) {
        network->d_weights[j][k] += d_input * inputs[i][k];
      }
    }
  }
}

/**
 * A pair of a formula and its good step, with the error that the header names for it.
 */
struct step_case {

  /**
   * What it is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The formula.
   *
   * @var enum gradient_check_formula formula.
   */
  enum gradient_check_formula formula;

  /**
   * The step.
   *
   * @var double step.
   */
  double step;

  /**
   * The limit of the error.
   *
   * @var double error_limit.
   */
  double error_limit;
};

/** {@inheritdoc} */
int run_network_unit_tests(void) {
  static const struct step_case cases[] = {
    {"two losses with the step 1e-5", GRADIENT_CHECK_TWO_LOSSES, 1e-5, 1e-9},
    {"four losses with the step 1e-3", GRADIENT_CHECK_FOUR_LOSSES, 1e-3, 1e-11},
  };
  struct network network = {
    .weights = {{0.8, -0.4}, {-0.3, 0.9}, {0.5, 0.6}},
    .biases = {0.1, -0.2, 0.7},
    .output_weights = {1.1, -0.7, 0.4},
    .output_bias = 0.25,
  };
  run_backward(&network);
  const struct parameter_block blocks[NETWORK_BLOCKS] = {
    {.name = "weights", .values = &network.weights[0][0], .gradient = &network.d_weights[0][0], .count = UNITS * INPUTS},
    {.name = "biases", .values = network.biases, .gradient = network.d_biases, .count = UNITS},
    {.name = "output weights", .values = network.output_weights, .gradient = network.d_output_weights, .count = UNITS},
    {.name = "output bias", .values = &network.output_bias, .gradient = &network.d_output_bias, .count = 1},
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const struct gradient_check_loss loss = {.calculate = calculate_network, .context = &network, .formula = cases[i].formula, .step = cases[i].step, .error_limit = cases[i].error_limit};
    struct gradient_check_result result;
    enum gradient_check_status status = gradient_check_list(blocks, NETWORK_BLOCKS, &loss, &result);
    failures += unit_test_report("a right gradient has the small error that the header names for", status == GRADIENT_CHECK_OK && result.value_count == 13, cases[i].name);
    double right_gradient = network.d_weights[1][0];
    network.d_weights[1][0] = right_gradient * 1.001;
    status = gradient_check_list(blocks, NETWORK_BLOCKS, &loss, &result);
    failures += unit_test_report("a gradient that is wrong by a thousandth is found with", status == GRADIENT_CHECK_WRONG_GRADIENT && result.block == 0 && result.place == 2, cases[i].name);
    network.d_weights[1][0] = right_gradient;
  }
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
