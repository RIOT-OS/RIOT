/*
 * SPDX-FileCopyrightText: 2015 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_msp430
 * @ingroup     drivers_periph_gpio
 * @{
 *
 * @file
 * @brief       Low-level GPIO driver implementation
 *
 * @author      Hauke Petersen <hauke.petersen@fu-berlin.de>
 *
 * @}
 */

#include "bitarithm.h"
#include "container.h"
#include "periph/gpio.h"
#include "periph/gpio_ll.h"

#ifdef MODULE_PERIPH_GPIO_IRQ
#  include "periph/gpio_ll_irq.h"
#endif

static msp430_port_t *_port(gpio_t pin)
{
    return (msp430_port_t *)gpio_port(pin >> 8);
}

static inline uint8_t _pin_mask(gpio_t pin)
{
    return (uint8_t)(pin & 0xff);
}

static uint8_t _pin_num(gpio_t pin)
{
    return bitarithm_lsb(_pin_mask(pin));
}

int gpio_init(gpio_t pin, gpio_mode_t mode)
{
    gpio_port_t port = gpio_get_port(pin);
    gpio_conf_t conf = { 0 };

    if (port == 0) {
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
        conf.initial_value = gpio_ll_read_output(port) & _pin_mask(pin);
        break;
    default:
        return -1;
    }

    if (gpio_ll_init(port, _pin_num(pin), conf) != 0) {
        return -1;
    }

    return 0;
}

#ifndef CPU_FAM_MSP430_FR5XX_FR6XX
void gpio_periph_mode(gpio_t pin, bool enable)
{
    REG8 *sel;
    msp430_port_t *port = _port(pin);

    if (port == NULL) {
        return;
    }

    if ((port == &PORT_1.base) || (port == &PORT_2.base)) {
        sel = &container_of(port, msp430_port_irq_t, base)->SEL;
    }
    else {
        sel = &container_of(port, msp430_port_noirq_t, base)->SEL;
    }

    if (enable) {
        *sel |= _pin_mask(pin);
    }
    else {
        *sel &= ~(_pin_mask(pin));
    }
}
#endif

bool gpio_read(gpio_t pin)
{
    msp430_port_t *port = _port(pin);
    if (port->DIR & _pin_mask(pin)) {
        return (int)(port->OD & _pin_mask(pin));
    }
    else {
        return (int)(port->IN & _pin_mask(pin));
    }
}

void gpio_set(gpio_t pin)
{
    _port(pin)->OD |= _pin_mask(pin);
}

void gpio_clear(gpio_t pin)
{
    _port(pin)->OD &= ~(_pin_mask(pin));
}

void gpio_toggle(gpio_t pin)
{
    _port(pin)->OD ^= _pin_mask(pin);
}

void gpio_write(gpio_t pin, bool value)
{
    if (value) {
        _port(pin)->OD |= _pin_mask(pin);
    }
    else {
        _port(pin)->OD &= ~(_pin_mask(pin));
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

    if (gpio_ll_irq(gpio_get_port(pin), _pin_num(pin), trig, cb, arg)) {
        return -1;
    }

    return 0;
}

void gpio_irq_enable(gpio_t pin)
{
    gpio_ll_irq_unmask_and_clear(gpio_get_port(pin), _pin_num(pin));
}

void gpio_irq_disable(gpio_t pin)
{
    gpio_ll_irq_mask(gpio_get_port(pin), _pin_num(pin));
}
#endif /* MODULE_PERIPH_GPIO_IRQ */
