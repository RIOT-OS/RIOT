/*
 * SPDX-FileCopyrightText: 2019 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup         tests
 * @{
 *
 * @file
 * @brief           Sample application for ARM CMSIS-NN package
 *
 * The network and its weights come from the CIFAR-10 example of CMSIS 5:
 * https://github.com/ARM-software/CMSIS_5/tree/5.7.0/CMSIS/NN/Examples/ARM/arm_nn_examples/cifar10
 * This file runs it with the s8 API of CMSIS-NN.
 *
 * The network was quantized for the q7 functions of CMSIS 5, which shift
 * the bias left and the result right by a power of two. With the s8 API,
 * the biases are stored on 32 bits and the right shift is a requantization
 * with a multiplier of 0.5 (2^30 in Q31) and a shift of (1 - right shift).
 *
 * @author          Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "arm_nnfunctions.h"
#include "macros/utils.h"

#include "parameter.h"
#include "weights.h"

#include "blob/input.h"

/* There are 10 different classes of objects in the CIFAR10 dataset */
#define CLASSES_NUMOF   10

/* Multiplier equal to 0.5 in Q31, see the description of the file */
#define REQUANT_MULTIPLIER  (1 << 30)

/* Softmax parameters for an input scale of ln(2), computed as in TFLM: the
 * softmax is then based on powers of two, like arm_softmax_q7 of CMSIS 5.
 * Input multiplier: ln(2) * 2^26 = 0.693 * 2^26 */
#define SOFTMAX_MULTIPLIER  (1488522236)
#define SOFTMAX_SHIFT       (26)
#define SOFTMAX_DIFF_MIN    (-31)

static const int8_t conv1_wt[CONV1_IM_CH * CONV1_KER_DIM * CONV1_KER_DIM * CONV1_OUT_CH] = CONV1_WT;
static const int8_t conv1_bias_q7[CONV1_OUT_CH] = CONV1_BIAS;

static const int8_t conv2_wt[CONV2_IM_CH * CONV2_KER_DIM * CONV2_KER_DIM * CONV2_OUT_CH] = CONV2_WT;
static const int8_t conv2_bias_q7[CONV2_OUT_CH] = CONV2_BIAS;

static const int8_t conv3_wt[CONV3_IM_CH * CONV3_KER_DIM * CONV3_KER_DIM * CONV3_OUT_CH] = CONV3_WT;
static const int8_t conv3_bias_q7[CONV3_OUT_CH] = CONV3_BIAS;

static const int8_t ip1_wt[IP1_DIM * IP1_OUT] = IP1_WT;
static const int8_t ip1_bias_q7[IP1_OUT] = IP1_BIAS;

static int32_t conv1_bias[CONV1_OUT_CH];
static int32_t conv2_bias[CONV2_OUT_CH];
static int32_t conv3_bias[CONV3_OUT_CH];
static int32_t ip1_bias[IP1_OUT];

/* Per channel requantization parameters, the same for all channels */
static int32_t multipliers[CONV1_OUT_CH];
static int32_t shifts[CONV1_OUT_CH];

static int8_t output_data[IP1_OUT];
static int8_t probabilities[IP1_OUT];

/* Scratch buffer of the convolution and fully connected functions */
static int16_t ctx_buffer[2 * CONV2_IM_CH * CONV2_KER_DIM * CONV2_KER_DIM];
static int8_t img_buffer1[CONV1_OUT_DIM * CONV1_OUT_DIM * CONV1_OUT_CH];
static int8_t img_buffer2[POOL1_OUT_DIM * POOL1_OUT_DIM * CONV1_OUT_CH];

static const char classes[CLASSES_NUMOF][6] = {
    "plane", "car", "bird", "cat", "deer", "dog", "frog", "horse", "ship", "truck" };

static void shift_bias(int32_t *bias, const int8_t *bias_q7, unsigned len, unsigned shift)
{
    for (unsigned i = 0; i < len; i++) {
        bias[i] = (int32_t)bias_q7[i] * (1 << shift);
    }
}

static int conv_relu(const int8_t *input, unsigned in_dim, unsigned in_ch,
                     const int8_t *weights, const int32_t *bias, unsigned out_ch,
                     unsigned ker_dim, unsigned padding, unsigned out_rshift,
                     int8_t *output, unsigned out_dim)
{
    const cmsis_nn_conv_params conv_params = {
        .input_offset = 0,
        .output_offset = 0,
        .stride = { .w = 1, .h = 1 },
        .padding = { .w = padding, .h = padding },
        .dilation = { .w = 1, .h = 1 },
        /* ReLU */
        .activation = { .min = 0, .max = INT8_MAX },
    };
    const cmsis_nn_dims input_dims = { .n = 1, .h = in_dim, .w = in_dim, .c = in_ch };
    const cmsis_nn_dims filter_dims = { .n = out_ch, .h = ker_dim, .w = ker_dim, .c = in_ch };
    const cmsis_nn_dims bias_dims = { .n = 1, .h = 1, .w = 1, .c = out_ch };
    const cmsis_nn_dims output_dims = { .n = 1, .h = out_dim, .w = out_dim, .c = out_ch };

    for (unsigned i = 0; i < out_ch; i++) {
        multipliers[i] = REQUANT_MULTIPLIER;
        shifts[i] = 1 - (int32_t)out_rshift;
    }
    const cmsis_nn_per_channel_quant_params quant_params = {
        .multiplier = multipliers,
        .shift = shifts,
    };

    /* arm_convolve_wrapper_s8() would also link the 1x1 and 1xN variants,
     * which are not used by this network */
    int32_t buffer_size = arm_convolve_s8_get_buffer_size(&input_dims, &filter_dims);
    if (buffer_size > (int32_t)sizeof(ctx_buffer)) {
        printf("Convolution buffer too small: %" PRId32 " bytes needed\n", buffer_size);
        return -1;
    }
    const cmsis_nn_context ctx = { .buf = ctx_buffer, .size = buffer_size };

    return arm_convolve_s8(&ctx, &conv_params, &quant_params, &input_dims, input,
                           &filter_dims, weights, &bias_dims, bias, NULL, &output_dims, output);
}

static int maxpool(const int8_t *input, unsigned in_dim, unsigned channels, unsigned ker_dim,
                   unsigned stride, unsigned padding, int8_t *output, unsigned out_dim)
{
    const cmsis_nn_pool_params pool_params = {
        .stride = { .w = stride, .h = stride },
        .padding = { .w = padding, .h = padding },
        .activation = { .min = INT8_MIN, .max = INT8_MAX },
    };
    const cmsis_nn_dims input_dims = { .n = 1, .h = in_dim, .w = in_dim, .c = channels };
    const cmsis_nn_dims filter_dims = { .n = 1, .h = ker_dim, .w = ker_dim, .c = 1 };
    const cmsis_nn_dims output_dims = { .n = 1, .h = out_dim, .w = out_dim, .c = channels };
    const cmsis_nn_context ctx = { .buf = NULL, .size = 0 };

    return arm_max_pool_s8(&ctx, &pool_params, &input_dims, input, &filter_dims,
                           &output_dims, output);
}

static int fully_connected(const int8_t *input, int8_t *output)
{
    const cmsis_nn_fc_params fc_params = {
        .input_offset = 0,
        .filter_offset = 0,
        .output_offset = 0,
        .activation = { .min = INT8_MIN, .max = INT8_MAX },
    };
    const cmsis_nn_per_tensor_quant_params quant_params = {
        .multiplier = REQUANT_MULTIPLIER,
        .shift = 1 - IP1_OUT_RSHIFT,
    };
    const cmsis_nn_dims input_dims = { .n = 1, .h = IP1_IM_DIM, .w = IP1_IM_DIM, .c = IP1_IM_CH };
    const cmsis_nn_dims filter_dims = { .n = IP1_DIM, .h = 1, .w = 1, .c = IP1_OUT };
    const cmsis_nn_dims bias_dims = { .n = 1, .h = 1, .w = 1, .c = IP1_OUT };
    const cmsis_nn_dims output_dims = { .n = 1, .h = 1, .w = 1, .c = IP1_OUT };

    int32_t buffer_size = arm_fully_connected_s8_get_buffer_size(&filter_dims);
    if (buffer_size > (int32_t)sizeof(ctx_buffer)) {
        printf("Fully connected buffer too small: %" PRId32 " bytes needed\n", buffer_size);
        return -1;
    }
    const cmsis_nn_context ctx = { .buf = ctx_buffer, .size = buffer_size };

    return arm_fully_connected_s8(&ctx, &fc_params, &quant_params, &input_dims, input,
                                  &filter_dims, ip1_wt, &bias_dims, ip1_bias, &output_dims,
                                  output);
}

static int run_network(void)
{
    const uint8_t *image_data = (const uint8_t *)input;

    /* input pre-processing: remove the mean of each color and scale */
    const int mean_data[3] = INPUT_MEAN_SHIFT;
    const unsigned scale_data[3] = INPUT_RIGHT_SHIFT;
    for (unsigned i = 0; i < input_len; i++) {
        unsigned color = i % 3;
        img_buffer2[i] = (int8_t)MIN(INT8_MAX, MAX(INT8_MIN,
                         (((image_data[i] - mean_data[color]) * (1 << 7))
                          + (1 << (scale_data[color] - 1))) >> scale_data[color]));
    }

    shift_bias(conv1_bias, conv1_bias_q7, CONV1_OUT_CH, CONV1_BIAS_LSHIFT);
    shift_bias(conv2_bias, conv2_bias_q7, CONV2_OUT_CH, CONV2_BIAS_LSHIFT);
    shift_bias(conv3_bias, conv3_bias_q7, CONV3_OUT_CH, CONV3_BIAS_LSHIFT);
    shift_bias(ip1_bias, ip1_bias_q7, IP1_OUT, IP1_BIAS_LSHIFT);

    /* conv1 + relu: img_buffer2 -> img_buffer1, pool1: img_buffer1 -> img_buffer2 */
    if (conv_relu(img_buffer2, CONV1_IM_DIM, CONV1_IM_CH, conv1_wt, conv1_bias, CONV1_OUT_CH,
                  CONV1_KER_DIM, CONV1_PADDING, CONV1_OUT_RSHIFT, img_buffer1,
                  CONV1_OUT_DIM) != ARM_CMSIS_NN_SUCCESS) {
        return -1;
    }
    if (maxpool(img_buffer1, CONV1_OUT_DIM, CONV1_OUT_CH, POOL1_KER_DIM, POOL1_STRIDE,
                POOL1_PADDING, img_buffer2, POOL1_OUT_DIM) != ARM_CMSIS_NN_SUCCESS) {
        return -1;
    }

    /* conv2 + relu: img_buffer2 -> img_buffer1, pool2: img_buffer1 -> img_buffer2 */
    if (conv_relu(img_buffer2, CONV2_IM_DIM, CONV2_IM_CH, conv2_wt, conv2_bias, CONV2_OUT_CH,
                  CONV2_KER_DIM, CONV2_PADDING, CONV2_OUT_RSHIFT, img_buffer1,
                  CONV2_OUT_DIM) != ARM_CMSIS_NN_SUCCESS) {
        return -1;
    }
    if (maxpool(img_buffer1, CONV2_OUT_DIM, CONV2_OUT_CH, POOL2_KER_DIM, POOL2_STRIDE,
                POOL2_PADDING, img_buffer2, POOL2_OUT_DIM) != ARM_CMSIS_NN_SUCCESS) {
        return -1;
    }

    /* conv3 + relu: img_buffer2 -> img_buffer1, pool3: img_buffer1 -> img_buffer2 */
    if (conv_relu(img_buffer2, CONV3_IM_DIM, CONV3_IM_CH, conv3_wt, conv3_bias, CONV3_OUT_CH,
                  CONV3_KER_DIM, CONV3_PADDING, CONV3_OUT_RSHIFT, img_buffer1,
                  CONV3_OUT_DIM) != ARM_CMSIS_NN_SUCCESS) {
        return -1;
    }
    if (maxpool(img_buffer1, CONV3_OUT_DIM, CONV3_OUT_CH, POOL3_KER_DIM, POOL3_STRIDE,
                POOL3_PADDING, img_buffer2, POOL3_OUT_DIM) != ARM_CMSIS_NN_SUCCESS) {
        return -1;
    }

    if (fully_connected(img_buffer2, output_data) != ARM_CMSIS_NN_SUCCESS) {
        return -1;
    }

    /* The output of the softmax is in [-128, 127] for a probability in [0, 1] */
    arm_softmax_s8(output_data, 1, CLASSES_NUMOF, SOFTMAX_MULTIPLIER, SOFTMAX_SHIFT,
                   SOFTMAX_DIFF_MIN, probabilities);

    return 0;
}

int main(void)
{
    printf("start execution\n");

    if (run_network() != 0) {
        puts("Network execution failed");
        return 1;
    }

    unsigned class_idx = 0;
    for (unsigned i = 1; i < CLASSES_NUMOF; i++) {
        if (probabilities[i] > probabilities[class_idx]) {
            class_idx = i;
        }
    }

    printf("Predicted class: %s (%u %%)\n", classes[class_idx],
           ((probabilities[class_idx] + 128) * 100 + 128) / 256);

    return 0;
}
