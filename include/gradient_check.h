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
 * @file gradient_check.h
 * @brief Tell whether the gradient that a backward pass has calculated is right.
 *
 * A wrong gradient is hard to see: the loss often falls all the same, only more slowly. This
 * library moves each value a little, calculates the loss again, and compares the change with the
 * gradient:
 *
 *    const struct gradient_check_loss loss = {
 *      .calculate = calculate_loss,
 *      .context = &network,
 *      .formula = GRADIENT_CHECK_FOUR_LOSSES,
 *      .step = 1e-3,
 *      .error_limit = 1e-6,
 *    };
 *    struct gradient_check_result result;
 *    enum gradient_check_status status = gradient_check_list(blocks, block_count, &loss, &result);
 *    if (status == GRADIENT_CHECK_OK) {
 *      printf("All %zu values of the gradient are right.\n", result.value_count);
 *    }
 *
 * What a program has to know:
 *
 * - The gradient comes first: calculate it for the values as they are, and then call a function of
 *   this library.
 * - A function with a kink, such as max(0, x), has no slope at the kink. When a value makes the
 *   loss cross one during its moves, the slope is wrong and the gradient may be right. Take other
 *   values for the check then, such as random ones, or a smaller step.
 * - In a network at its start, many gradients are 0, because the weights of its last layer are. The
 *   other gradients aren't checked there. Give each value a small random move first, with
 *   gradient_check_move_values().
 * - When all gradients of a block are tiny, the rounding errors of the loss are large beside them,
 *   and a right gradient is called wrong. With a loss around 100, a step of 1e-5 and a limit of
 *   1e-6, this begins with gradients below about 1e-3. A softmax that is almost certain has such
 *   gradients. Take smaller values for the check then.
 * - A check needs two or four losses for each value, and two more. So take a small model, and only
 *   a few examples.
 *
 * The library asks for no memory, prints nothing, and keeps nothing between two calls. So several
 * threads can use it at the same time, each with a model of its own.
 */

#ifndef GRADIENT_CHECK_H
#define GRADIENT_CHECK_H

#include <stddef.h>
#include <parameter.h>
#include "gradient_check_status_codes.h"

/**
 * Calculates the loss for the values as they are now.
 *
 * It gives the same number for the same values each time, bit for bit. So a dropout needs the same
 * draws in each call, or none, and a training a learning rate of 0. It changes neither the values
 * nor the gradient that is checked: when it writes a gradient too, as a training does, the check
 * gets a copy of the first one.
 *
 * @param void *context
 *   The context of the struct gradient_check_loss.
 *
 * @return double
 *   The loss, or any other number whose gradient is checked. NaN when it can't be calculated.
 */
typedef double (*gradient_check_loss_function)(void *context);

/**
 * How a slope is calculated from losses. The number of an entry is the number of losses that each
 * value needs, so 0 is none of them: a formula that nobody chose is refused.
 */
enum gradient_check_formula {

  /**
   * One step to each side: (f(x + h) - f(x - h)) / (2 h). The error of the formula shrinks with the
   * second power of the step. For values and losses around 1, 1e-5 is a good step, and a right
   * gradient has an error below about 1e-9.
   */
  GRADIENT_CHECK_TWO_LOSSES = 2,

  /**
   * Two steps to each side: (8 (f(x + h) - f(x - h)) - (f(x + 2h) - f(x - 2h))) / (12 h). The error
   * of the formula shrinks with the fourth power of the step. For values and losses around 1, 1e-3
   * is a good step, and a right gradient has an error below about 1e-11.
   */
  GRADIENT_CHECK_FOUR_LOSSES = 4,
};

/**
 * A loss, how its slopes are measured, and how far the gradient may be from them. Each field but
 * the context has to be set.
 */
struct gradient_check_loss {

  /**
   * What calculates the loss.
   *
   * @var gradient_check_loss_function calculate.
   */
  gradient_check_loss_function calculate;

  /**
   * What it gets with each call, such as the model with its examples. It may be NULL.
   *
   * @var void *context.
   */
  void *context;

  /**
   * How many losses give a slope.
   *
   * @var enum gradient_check_formula formula.
   */
  enum gradient_check_formula formula;

  /**
   * How far a value is moved: above 0 and finite. A larger step makes the error of the formula
   * larger, and a smaller one the rounding error of the loss.
   *
   * @var double step.
   */
  double step;

  /**
   * The largest error that a right gradient may have: above 0 and finite. The error has to be below
   * it. gradient_check_measure_slope() compares nothing and doesn't look at it.
   *
   * @var double error_limit.
   */
  double error_limit;
};

/**
 * What a check has found. It is written for a right gradient and for a wrong one. Every other
 * answer is a refusal: nothing is known about the gradient then.
 */
struct gradient_check_result {

  /**
   * The largest error of a block: its largest difference between the gradient and the slope,
   * divided by the largest one of all its gradients and slopes. So 0.5 is an error of half the
   * size, and a gradient with the wrong sign has the error 2 when all its values have the same
   * size.
   *
   * For a block without any effect on the loss, the difference is divided by the largest gradient
   * of the whole list, because its own numbers are rounding errors only.
   *
   * NaN after a refusal, so a comparison with a limit is false then.
   *
   * @var double largest_error.
   */
  double largest_error;

  /**
   * How many values were compared: all of them, also when the gradient is wrong, or 0 after a
   * refusal.
   *
   * @var size_t value_count.
   */
  size_t value_count;

  /**
   * The place of the block with the largest error in the list, 0 for a check of one block, and
   * SIZE_MAX after a refusal.
   *
   * @var size_t block.
   */
  size_t block;

  /**
   * The place of the value with the largest difference in this block. SIZE_MAX after a refusal.
   *
   * @var size_t place.
   */
  size_t place;

  /**
   * The gradient of this value, as the backward pass has calculated it. NaN after a refusal.
   *
   * @var double gradient.
   */
  double gradient;

  /**
   * The slope that was measured for it. NaN after a refusal.
   *
   * @var double slope.
   */
  double slope;

  /**
   * The place of the block that was refused, such as one with a NaN. SIZE_MAX when none was, and
   * when the refusal isn't about a single block.
   *
   * @var size_t refused_block.
   */
  size_t refused_block;
};

/**
 * Compare the gradient of a whole model with the slopes of its loss.
 *
 * Each value is moved, and has its own number again afterwards, bit for bit, also after a refusal.
 *
 * @param const struct parameter_block *blocks
 *   The parameters of the model with their gradient, as the model lists them. The list has to pass
 *   parameter_check(). A block on which no loss depends has the mark is_without_effect.
 * @param size_t block_count
 *   How many blocks the list has.
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param struct gradient_check_result *result_out
 *   Receives what was found.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK when each value was compared and the gradient is right: its largest error is
 *   below the limit.
 *   GRADIENT_CHECK_WRONG_GRADIENT when each value was compared and the largest error isn't below
 *   the limit. The result names the place.
 *   GRADIENT_CHECK_BAD_ARGUMENT for a NULL pointer, for a loss without its function, its formula,
 *   its step or its limit, for a list without a gradient, and for a block without a name, without
 *   values or with the count 0.
 *   GRADIENT_CHECK_WRONG_FORM for blocks that don't belong together, as parameter_check() says: two
 *   with one name, or only some of them with a gradient.
 *   GRADIENT_CHECK_NOTHING_TO_COMPARE for a list without a block, and for one whose blocks are all
 *   without effect and have only gradients of 0.
 *   GRADIENT_CHECK_NOT_FINITE for a value or a gradient that is NaN or infinite.
 *   GRADIENT_CHECK_ZERO_GRADIENT for a block whose gradients are all 0, unless it is marked as
 *   without effect: its backward pass was probably forgotten.
 *   GRADIENT_CHECK_STEP_TOO_SMALL when a value is so large that it can't be moved by this step: its
 *   digits end before those of the step. The real move is longer or shorter by more than half of
 *   error_limit, as a part of the step, or by more than 1 %. Take smaller values or a larger step
 *   then. With a limit of 1e-6, this begins at values around 1e5 for a step of 1e-5, and around
 *   1e7 for a step of 1e-3.
 *   GRADIENT_CHECK_CALLBACK_FAILED for a loss that is NaN or infinite.
 *   GRADIENT_CHECK_LOSS_CHANGES when the loss for the values as they are isn't the same before the
 *   check and after it, or when its function was seen to change a value or a gradient. A value that
 *   it has changed on its own stays changed.
 *   GRADIENT_CHECK_TOO_LARGE when a moved value or the difference of two losses is infinite.
 */
enum gradient_check_status gradient_check_list(const struct parameter_block *blocks, size_t block_count, const struct gradient_check_loss *loss, struct gradient_check_result *result_out);

/**
 * Compare one gradient with the slopes of a loss, such as the gradient of the input of a layer. It
 * is gradient_check_list() for a list with one block:
 *
 *    const struct parameter_block block = {
 *      .values = input,
 *      .gradient = input_gradient,
 *      .count = 4,
 *    };
 *    enum gradient_check_status status = gradient_check_block(&block, &loss, &result);
 *
 * @param const struct parameter_block *block
 *   The values and their gradient. Each value has its own number again afterwards. A single block
 *   needs no name.
 * @param const struct gradient_check_loss *loss
 *   The loss.
 * @param struct gradient_check_result *result_out
 *   Receives what was found.
 *
 * @return enum gradient_check_status
 *   What gradient_check_list() gives. A gradient that is 0 everywhere is refused, so the slopes of
 *   such a one have to be looked at with gradient_check_measure_slope().
 */
enum gradient_check_status gradient_check_block(const struct parameter_block *block, const struct gradient_check_loss *loss, struct gradient_check_result *result_out);

/**
 * A generator of random numbers that belongs to the program: each call gives the next number, 0 or
 * more and less than 1. prng_uniform() of libprng is one, with the address of its struct prng as
 * the context.
 *
 * @param void *context
 *   What gradient_check_move_values() got for the generator.
 *
 * @return double
 *   The number.
 */
typedef double (*gradient_check_uniform_function)(void *context);

/**
 * Move each value of a model by a small random number, for a check at another place.
 *
 * In a network at its start, the weights of the last layer are often 0. Then the layers before it
 * have no gradient, and nobody can see whether their backward pass is right. So move the values
 * first, calculate the gradient for the new ones, and then check it:
 *
 *    status = gradient_check_move_values(blocks, block_count, prng_uniform, &prng, 0.1);
 *
 * A value gets largest_move * (2 * number - 1) on top, with one number of the generator for each
 * value, in the order of the list. So the same numbers give the same moves. A move of 0.1 is a good
 * one for values around 1.
 *
 * A value can keep its number, and the status is GRADIENT_CHECK_OK all the same. The sum is rounded
 * to a double, so a large value loses a small move: 1e17 + 0.1 is 1e17. And the number 0.5 is a
 * move of 0, so a generator that always gives 0.5 moves nothing. A gradient that is still 0
 * everywhere afterwards is refused by gradient_check_list().
 *
 * @param const struct parameter_block *blocks
 *   The parameters of the model, as for gradient_check_list(). They need no gradient. One that is
 *   there stays as it is, and belongs to the values from before the move.
 * @param size_t block_count
 *   How many blocks the list has.
 * @param gradient_check_uniform_function uniform
 *   The generator.
 * @param void *context
 *   What the generator gets with each call. It may be NULL.
 * @param double largest_move
 *   How far a value is moved at most, to either side: above 0 and finite.
 *
 * @return enum gradient_check_status
 *   GRADIENT_CHECK_OK when each value got its move, also one that the rounding has taken away. It
 *   says nothing about a gradient here.
 *   GRADIENT_CHECK_BAD_ARGUMENT for a NULL pointer, for a largest move that isn't above 0 and
 *   finite, and for a block without a name, without values or with the count 0.
 *   GRADIENT_CHECK_WRONG_FORM for blocks that don't belong together, as parameter_check() says.
 *   GRADIENT_CHECK_NOTHING_TO_COMPARE for a list without a block.
 *   GRADIENT_CHECK_NOT_FINITE for a value that is NaN or infinite.
 *   GRADIENT_CHECK_TOO_LARGE for a value that a move could make infinite.
 *   After each of these, no value has moved, and no number was drawn.
 *   GRADIENT_CHECK_CALLBACK_FAILED when the generator gives a number that isn't in [0, 1). The
 *   values before this one have moved then, and the others are as they were.
 */
enum gradient_check_status gradient_check_move_values(const struct parameter_block *blocks, size_t block_count, gradient_check_uniform_function uniform, void *context, double largest_move);

/**
 * Measure how a loss changes with one value, without any gradient. It is for a test that compares
 * the slope on its own, such as the slope of a function at one place, which may be 0:
 *
 *    double slope = gradient_check_measure_slope(&loss, &x);
 *
 * @param const struct gradient_check_loss *loss
 *   The loss. Its limit isn't used.
 * @param double *value
 *   The value. It has its own number again afterwards.
 *
 * @return double
 *   The slope. NaN for everything that gradient_check_list() refuses, so a comparison with it is
 *   false. Without a limit, a real move may be up to 1 % longer or shorter than the step.
 */
double gradient_check_measure_slope(const struct gradient_check_loss *loss, double *value);

#endif // GRADIENT_CHECK_H
