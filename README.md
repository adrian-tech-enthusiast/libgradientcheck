# libgradientcheck

| **Language** | **Coverage** |
|---|---|
| ![C11](.github/language.svg) | [![coverage](.github/coverage.svg)](https://github.com/adrian-tech-enthusiast/libgradientcheck/actions/workflows/unit-tests.yml) |

A small C library that tells whether the gradient of a model is right. A wrong gradient is hard to
see: the training often works all the same, only worse. This library moves each parameter a little,
calculates the loss again, and compares the change with the gradient that the backward pass gave.

## Features

- **A whole model in one call:** `gradient_check_list()` takes the model's list of parameters, as
  [libparameter](https://github.com/adrian-tech-enthusiast/libparameter) has it.
- **The answer says whether the gradient is right.** The limit for the error is a field of the loss,
  so a program can't forget to compare the error with it.
- **It names the place:** the block and the value with the largest error, its gradient, and the
  slope that was measured.
- **Two formulas:** with two losses for each value, or with four, which are about a hundred times as
  exact.
- **A model at its start can be checked too:** `gradient_check_move_values()` moves each value a
  little first, because a last layer of zeros leaves the layers before it without a gradient.
- **It finds a forgotten backward pass:** a block whose gradients are all 0 is refused, unless the
  model says that no loss depends on it.
- **It finds a loss that can't be checked:** one that draws random numbers, that learns, or that
  changes the values.
- **The model stays as it is:** each value has its own number again afterwards, bit for bit, also
  after a refusal.
- **Nothing hidden:** the library asks for no memory, prints nothing, and keeps nothing between two
  calls. Several threads can use it at the same time, each with a model of its own.

## Standards and papers

| Source | What the library takes from it | Where |
|---|---|---|
| [NIST Digital Library of Mathematical Functions](https://dlmf.nist.gov/3.4#i), section 3.4(i), formulas 3.4.6 and 3.4.9 with `t = 0` | the slope from one step to each side, and from two | `GRADIENT_CHECK_TWO_LOSSES`, `GRADIENT_CHECK_FOUR_LOSSES` |

## Requirements

You need a C compiler, such as `gcc` or `clang`. This library comes first:

| Library | Version | What it does here |
|---|---|---|
| [libparameter](https://github.com/adrian-tech-enthusiast/libparameter#installation) | [1.0.0](https://github.com/adrian-tech-enthusiast/libparameter/releases/tag/v1.0.0) or later | has the type of the list of parameters, and tells whether a list is complete |

The build also needs these two, of which it takes only headers. `.github/build.sh` fetches them. A
program that uses libgradientcheck doesn't need them:

| Library | Version | What it does here |
|---|---|---|
| [libnum](https://github.com/adrian-tech-enthusiast/libnum#installation) | [2.2.0](https://github.com/adrian-tech-enthusiast/libnum/releases/tag/v2.2.0) or later | answers small questions about numbers |
| [liballocator](https://github.com/adrian-tech-enthusiast/liballocator#installation) | [4.2.0](https://github.com/adrian-tech-enthusiast/liballocator/releases/tag/v4.2.0) or later | is needed to build libparameter |

Only the tests need [libtest](https://github.com/adrian-tech-enthusiast/libtest) and
[libprng](https://github.com/adrian-tech-enthusiast/libprng), and `.github/build.sh` fetches both.

## Installation

The newest version is on the
[releases page](https://github.com/adrian-tech-enthusiast/libgradientcheck/releases). These commands
install version 1.0.1:

1. Install libparameter, and then download the library and its two headers:

   ```bash
   VERSION=v1.0.1
   sudo curl -fL https://github.com/adrian-tech-enthusiast/libgradientcheck/releases/download/$VERSION/libgradientcheck.so.1 -o /usr/local/lib/libgradientcheck.so.1
   sudo ln -sf libgradientcheck.so.1 /usr/local/lib/libgradientcheck.so
   for header in gradient_check gradient_check_status_codes; do
     sudo curl -fL https://raw.githubusercontent.com/adrian-tech-enthusiast/libgradientcheck/$VERSION/include/$header.h -o /usr/local/include/$header.h
   done
   ```

2. Tell the system where it is. The second command prints the path when it is found:

   ```bash
   sudo ldconfig
   ldconfig -p | grep libgradientcheck.so
   ```

To put the library into your program instead, download `libgradientcheck.a` from the same release,
and `libparameter.a` from its own, and link them in this order:

```bash
gcc -o my_program my_program.c libgradientcheck.a libparameter.a -lm
```

To build the library yourself, clone the repository, run `.github/build.sh`, and then
`sudo .github/build.sh install`, which writes to `/usr/local`, or to the folder in `PREFIX`. It
compiles with `-ffp-contract=off`, so an error has the same bits with every instruction set of a
64-bit x86 machine.

## Usage

### Example 1: check a model

This model has three weights and a bias. Its loss for an example with the answer 1 is the logarithm
of `1 + exp(-z)`, and `z` is the sum of each weight times its input, plus the bias:

```c
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <gradient_check.h>
#include <parameter.h>

struct model {
  double weights[3];
  double bias;
  double d_weights[3];
  double d_bias;
};

static const double input[3] = {0.5, -1.0, 2.0};

static double calculate_loss(void *context) {
  const struct model *model = context;
  double z = model->bias;
  for (int i = 0; i < 3; i++) {
    z += model->weights[i] * input[i];
  }
  double power = exp(-z);
  return log1p(power);
}

static void run_backward(struct model *model) {
  double z = model->bias;
  for (int i = 0; i < 3; i++) {
    z += model->weights[i] * input[i];
  }
  double d_z = -1.0 / (1.0 + exp(z));
  for (int i = 0; i < 3; i++) {
    model->d_weights[i] = d_z * input[i];
  }
  model->d_bias = d_z;
}

int main(void) {
  struct model model = {.weights = {0.3, -0.2, 0.1}, .bias = 0.4};
  run_backward(&model);
  const struct parameter_block blocks[2] = {
    {.name = "weights", .values = model.weights, .gradient = model.d_weights, .count = 3, .takes_decay = true},
    {.name = "bias", .values = &model.bias, .gradient = &model.d_bias, .count = 1},
  };

  // Good steps are 1e-5 with two losses, and 1e-3 with four.
  const struct gradient_check_loss loss = {
    .calculate = calculate_loss,
    .context = &model,
    .formula = GRADIENT_CHECK_FOUR_LOSSES,
    .step = 1e-3,
    .error_limit = 1e-9,
  };
  struct gradient_check_result result;
  enum gradient_check_status status = gradient_check_list(blocks, 2, &loss, &result);
  const char *sentence = gradient_check_status_text(status);
  printf("%s It has %zu values.\n", sentence, result.value_count);

  model.d_weights[1] = -model.d_weights[1]; // A mistake: a wrong sign.
  status = gradient_check_list(blocks, 2, &loss, &result);
  if (status == GRADIENT_CHECK_WRONG_GRADIENT) {
    printf("Value %zu of the block \"%s\" has the gradient %.4f, and the slope %.4f.\n", result.place, blocks[result.block].name, result.gradient, result.slope);
  }
  return EXIT_SUCCESS;
}
```

It prints:

```text
The gradient is right. It has 4 values.
Value 1 of the block "weights" has the gradient -0.2789, and the slope 0.2789.
```

### Example 2: the slope of a function

A test of a single function needs no list. `gradient_check_measure_slope()` gives the slope at one
value:

```c
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <gradient_check.h>

static double calculate_tanh(void *context) {
  const double *x = context;
  return tanh(*x);
}

int main(void) {
  double x = 0.5;
  const struct gradient_check_loss loss = {
    .calculate = calculate_tanh,
    .context = &x,
    .formula = GRADIENT_CHECK_FOUR_LOSSES,
    .step = 1e-3,
  };
  double slope = gradient_check_measure_slope(&loss, &x);
  double y = tanh(x);
  printf("The slope is %.10f, and 1 - tanh(x) * tanh(x) is %.10f.\n", slope, 1.0 - (y * y));
  return EXIT_SUCCESS;
}
```

It prints:

```text
The slope is 0.7864477330, and 1 - tanh(x) * tanh(x) is 0.7864477330.
```

### A network at its start

Many networks begin with a last layer of zeros. Then no error comes back to the layers before it,
their gradients are all 0, and a check refuses them with `GRADIENT_CHECK_ZERO_GRADIENT`. Move each
value a little first, and then calculate the gradient for the new values:

```c
struct prng prng = prng_start(1);
enum gradient_check_status status = gradient_check_move_values(blocks, block_count, prng_uniform, &prng, 0.1);
```

Each value moves by 0.1 at most, to either side. The random numbers come from your program. This is
the generator of [libprng](https://github.com/adrian-tech-enthusiast/libprng). Any other function
works too, when it takes a pointer and gives a `double` in `[0, 1)`.

### What a check needs

- **The gradient comes first:** calculate it for the values as they are, and then call the check.
- **The loss is the same each time.** A model with a dropout needs the same draws for each loss, or
  none. A training needs the learning rate 0, and the check a copy of its gradient.
- **No value is near a kink.** A function such as `max(0, x)` has no slope at 0. When a value makes
  the loss cross it, the slope is wrong and the gradient may be right. Take other values then.
- **The last layer isn't 0.** In a network at its start, many gradients are 0 because the weights
  of its last layer are. Move each value first, with `gradient_check_move_values()`.
- **The values aren't too large.** When all gradients of a block are tiny, the rounding errors of
  the loss are large beside them, and a right gradient is called wrong.
- **The model is small:** each value needs two or four losses.

### Compiling

Save the example as `my_program.c`, and link it with the library:

```bash
gcc -o my_program my_program.c -lgradientcheck -lparameter -lm
```

## API

Each function is described in [`include/gradient_check.h`](include/gradient_check.h):

| Function | What it does |
|---|---|
| `enum gradient_check_status gradient_check_list(const struct parameter_block *blocks, size_t block_count, const struct gradient_check_loss *loss, struct gradient_check_result *result_out)` | compares the gradient of a whole model with the slopes of its loss |
| `enum gradient_check_status gradient_check_block(const struct parameter_block *block, const struct gradient_check_loss *loss, struct gradient_check_result *result_out)` | does the same for one array, such as the input of a layer. It needs no name |
| `enum gradient_check_status gradient_check_move_values(const struct parameter_block *blocks, size_t block_count, gradient_check_uniform_function uniform, void *context, double largest_move)` | moves each value by a small random number, before the gradient is calculated |
| `double gradient_check_measure_slope(const struct gradient_check_loss *loss, double *value)` | measures the slope for one value, and compares nothing. NaN when it can't |

What the program gives in `struct gradient_check_loss`:

| Field | What it is |
|---|---|
| `calculate` | your function, which calculates the loss for the values as they are now |
| `context` | your own data, which it gets with each call |
| `formula` | `GRADIENT_CHECK_TWO_LOSSES` or `GRADIENT_CHECK_FOUR_LOSSES` |
| `step` | how far a value is moved |
| `error_limit` | the error of a right gradient is below it |

[`include/gradient_check_status_codes.h`](include/gradient_check_status_codes.h) has every answer,
and `gradient_check_status_text()`, which gives the sentence for one:

| Status | When |
|---|---|
| `GRADIENT_CHECK_OK` | each value was compared, and the gradient is right |
| `GRADIENT_CHECK_WRONG_GRADIENT` | each value was compared, and the gradient is wrong |
| `GRADIENT_CHECK_BAD_ARGUMENT` | a pointer is `NULL`, a field of the loss isn't set, a block isn't complete, there is no gradient, or the largest move isn't above 0 and finite |
| `GRADIENT_CHECK_NOT_FINITE` | a value or its gradient is NaN or infinite |
| `GRADIENT_CHECK_TOO_LARGE` | a number on the way is infinite, or the list has more values than any memory |
| `GRADIENT_CHECK_WRONG_FORM` | the blocks don't belong together, such as two with one name |
| `GRADIENT_CHECK_CALLBACK_FAILED` | a loss is NaN or infinite, or the generator gave a number that isn't in `[0, 1)` |
| `GRADIENT_CHECK_NOTHING_TO_COMPARE` | there is no value, or only blocks without effect whose gradients are 0 |
| `GRADIENT_CHECK_ZERO_GRADIENT` | the gradients of a block are all 0, and it has no mark that they have to be |
| `GRADIENT_CHECK_STEP_TOO_SMALL` | a value is so large that the step doesn't move it by its own length, as exactly as the limit asks |
| `GRADIENT_CHECK_LOSS_CHANGES` | the loss isn't the same for the same values |

The error of a block is its largest difference between a gradient and its slope, divided by the
largest one of all its gradients and slopes. A block that is marked as being without effect has only
rounding errors, so its difference is divided by the largest gradient of the whole model.

## How it is built

The library has five parts, one file each in `src/`:

| File | Its part |
|---|---|
| `compare.c` | the gradient of a model: its blocks, their errors, and the largest one |
| `slopes.c` | the slope for one value, with both formulas |
| `move.c` | the small random move of each value, before a check |
| `list_form.c` | whether the blocks of a list belong together, for a check and for a move |
| `status_codes.c` | the sentence for each answer |

This is the way of `gradient_check_list()`:

1. It looks at the loss and at the list, and then at each number, before it calculates anything.
2. It calculates the loss once, for the values as they are.
3. For each value, it moves the value to both sides, calculates the losses, puts its own number
   back, and compares the slope with the gradient.
4. It calculates the loss once more. When it isn't the same as at the start, the loss can't be
   checked, and the slopes mean nothing.
5. It gives the block with the largest error, and compares the error with the limit.

## Contributing

Bug reports and pull requests are welcome.

1. Fork the repository, and create a branch for your change.
2. Make the change with a test for it, and run `.github/build.sh`, which builds the library and runs
   the tests.
3. Open a pull request that says what you changed and why.

What you send in comes under Apache-2.0 too, as section 5 of the license says.

## License

[Apache License 2.0](LICENSE). You may use, change and pass on the library, also in a program that
is closed or sold. The license, the copyright lines and [NOTICE](NOTICE) have to stay with it, and a
file that you change has to say so.

To credit the library, name it with its author and its address:

> libgradientcheck by Adrián Morelos,
> https://github.com/adrian-tech-enthusiast/libgradientcheck

[CITATION.cff](CITATION.cff) has the same for a program that writes a list of references.

## Contact

Mr. Adrián Morelos, <adrian.tech.enthusiast@gmail.com>
