/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_msp430_fr5xx_fr6xx
 * @ingroup     drivers_periph_gpio_ll
 * @{
 *
 * @file
 * @brief       Peripheral GPIO Low-Level API implementation for the MSP430
 *              FR5xx/FR6xx GPIO peripheral
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 *
 * @}
 */

#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>

#include "periph/gpio_ll.h"

static_assert(offsetof(msp430_fr_port_t, REN) == 0x06, "PxREN offset wrong");
static_assert(offsetof(msp430_fr_port_t, SEL0) == 0x0a, "PxSEL0 offset wrong");
static_assert(offsetof(msp430_fr_port_t, SEL1) == 0x0c, "PxSEL1 offset wrong");
static_assert(offsetof(msp430_fr_port_t, SELC) == 0x16, "PxSELC offset wrong");
static_assert(offsetof(msp430_fr_port_t, IES) == 0x18, "PxIES offset wrong");
static_assert(offsetof(msp430_fr_port_t, IE) == 0x1a, "PxIE offset wrong");
static_assert(offsetof(msp430_fr_port_t, IFG) == 0x1c, "PxIFG offset wrong");

int gpio_ll_init(gpio_port_t port, uint8_t pin, gpio_conf_t conf)
{
    msp430_fr_port_t *p = (void *)port;
    uword_t mask = 1U << pin;
    bool initial_value = conf.initial_value;
    bool pull = false;

    switch (conf.state) {
    case GPIO_INPUT:
    case GPIO_OUTPUT_PUSH_PULL:
        break;
    default:
        return -ENOTSUP;
    }

    switch (conf.pull) {
    case GPIO_FLOATING:
        break;
    case GPIO_PULL_UP:
        pull = true;
        initial_value = true;
        break;
    case GPIO_PULL_DOWN:
        pull = true;
        initial_value = false;
        break;
    default:
        return -ENOTSUP;
    }

    /* No need to disable IRQs, BIS.B and BIC.B instructions are atomic */
    if (pull && (conf.state == GPIO_INPUT)) {
        p->REN |= mask;
    }
    else {
        p->REN &= ~mask;
    }

    if (initial_value) {
        p->OD |= mask;
    }
    else {
        p->OD &= ~mask;
    }

    if (conf.state == GPIO_OUTPUT_PUSH_PULL) {
        p->DIR |= mask;
    }
    else {
        p->DIR &= ~mask;
    }

    return 0;
}

gpio_conf_t gpio_ll_query_conf(gpio_port_t port, uint8_t pin)
{
    msp430_fr_port_t *p = (void *)port;
    uword_t mask = 1U << pin;
    gpio_conf_t result = { 0 };

    if (p->DIR & mask) {
        result.state = GPIO_OUTPUT_PUSH_PULL;
        result.initial_value = p->OD & mask;
    }
    else {
        result.state = GPIO_INPUT;
        result.initial_value = p->IN & mask;
        if (p->REN & mask) {
            result.pull = (p->OD & mask) ? GPIO_PULL_UP : GPIO_PULL_DOWN;
        }
    }

    return result;
}

void msp430_gpio_set_function(gpio_t pin, msp430_gpio_func_t func)
{
    msp430_fr_port_t *p = (void *)gpio_get_port(pin);
    uint8_t mask = pin & 0xff;

    /* Changing SEL0 and SEL1 one after another may result in a transient
     * selection of a third function. This is fine, as the pin direction is
     * controlled by the module anyway for peripheral functions. */
    if (func & MSP430_GPIO_FUNC_SECONDARY) {
        p->SEL1 |= mask;
    }
    else {
        p->SEL1 &= ~mask;
    }

    if (func & MSP430_GPIO_FUNC_PRIMARY) {
        p->SEL0 |= mask;
    }
    else {
        p->SEL0 &= ~mask;
    }
}
