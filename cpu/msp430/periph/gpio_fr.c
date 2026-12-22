/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_msp430_fr5xx_fr6xx
 * @ingroup     drivers_periph_gpio
 * @{
 *
 * @file
 * @brief       GPIO driver implementation for the MSP430 FR5xx/FR6xx family
 *              on top of the GPIO Low-Level API
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 *
 * @}
 */

#include "periph/gpio.h"
#include "periph/gpio_ll.h"

#ifdef MODULE_PERIPH_GPIO_IRQ
#  include "periph/gpio_ll_irq.h"
#endif

int gpio_init(gpio_t pin, gpio_mode_t mode)
{
    gpio_conf_t conf = { 0 };

    if (!is_gpio_port_num_valid(pin >> 8)) {
        return -1;
    }

    switch (mode) {
    case GPIO_IN:
        conf.state = GPIO_INPUT;
        break;
    case GPIO_IN_PD:
        conf.state = GPIO_INPUT;
        conf.pull = GPIO_PULL_DOWN;
        break;
    case GPIO_IN_PU:
        conf.state = GPIO_INPUT;
        conf.pull = GPIO_PULL_UP;
        break;
    case GPIO_OUT:
        conf.state = GPIO_OUTPUT_PUSH_PULL;
        conf.initial_value = gpio_ll_read_output(gpio_get_port(pin)) & (pin & 0xff);
        break;
    default:
        return -1;
    }

    gpio_port_t port = gpio_get_port(pin);
    msp430_gpio_set_function(pin, MSP430_GPIO_FUNC_GPIO);
    return gpio_ll_init(port, gpio_get_pin_num(pin), conf);
}

bool gpio_read(gpio_t pin)
{
    return gpio_ll_read(gpio_get_port(pin)) & (pin & 0xff);
}

void gpio_set(gpio_t pin)
{
    gpio_ll_set(gpio_get_port(pin), pin & 0xff);
}

void gpio_clear(gpio_t pin)
{
    gpio_ll_clear(gpio_get_port(pin), pin & 0xff);
}

void gpio_toggle(gpio_t pin)
{
    gpio_ll_toggle(gpio_get_port(pin), pin & 0xff);
}

void gpio_write(gpio_t pin, bool value)
{
    if (value) {
        gpio_set(pin);
    }
    else {
        gpio_clear(pin);
    }
}

#ifdef MODULE_PERIPH_GPIO_IRQ
int gpio_init_int(gpio_t pin, gpio_mode_t mode, gpio_flank_t flank,
                  gpio_cb_t cb, void *arg)
{
    gpio_irq_trig_t trig;

    switch (flank) {
    case GPIO_RISING:
        trig = GPIO_TRIGGER_EDGE_RISING;
        break;
    case GPIO_FALLING:
        trig = GPIO_TRIGGER_EDGE_FALLING;
        break;
    default:
        return -1;
    }

    if (gpio_init(pin, mode) != 0) {
        return -1;
    }

    return gpio_ll_irq(gpio_get_port(pin), gpio_get_pin_num(pin), trig, cb, arg);
}

void gpio_irq_enable(gpio_t pin)
{
    gpio_ll_irq_unmask_and_clear(gpio_get_port(pin), gpio_get_pin_num(pin));
}

void gpio_irq_disable(gpio_t pin)
{
    gpio_ll_irq_mask(gpio_get_port(pin), gpio_get_pin_num(pin));
}
#endif /* MODULE_PERIPH_GPIO_IRQ */
