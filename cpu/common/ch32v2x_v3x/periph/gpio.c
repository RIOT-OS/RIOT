/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_common_ch32v2x_v3x
 * @brief   CH32V20x and CH32V30x GPIO driver
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include <assert.h>

#include "container.h"
#include "irq.h"
#include "periph/gpio.h"

static GPIO_TypeDef *const _ports[] = {
    GPIOA, GPIOB, GPIOC, GPIOD,
#ifdef GPIOE
    GPIOE,
#endif
};

static inline GPIO_TypeDef *_port(gpio_t pin)
{
    assert((pin >> 8) < ARRAY_SIZE(_ports) && (pin & 0xff) < 16);
    return _ports[pin >> 8];
}

static inline uint32_t _mask(gpio_t pin)
{
    return 1U << (pin & 0xf);
}

int gpio_init(gpio_t pin, gpio_mode_t mode)
{
    unsigned index = pin >> 8;
    if (index >= ARRAY_SIZE(_ports) || (pin & 0xff) >= 16) {
        return -1;
    }

    uint32_t cfg;
    switch (mode) {
        case GPIO_IN:
            cfg = GPIO_CFGLR_CNF0_0;
            break;
        case GPIO_IN_PD:
        case GPIO_IN_PU:
            cfg = GPIO_CFGLR_CNF0_1;
            break;
        case GPIO_OUT:
            cfg = GPIO_CFGLR_MODE0_1;    /* Push-pull, 2 MHz */
            break;
        case GPIO_OD:
            cfg = GPIO_CFGLR_MODE0_1 | GPIO_CFGLR_CNF0_0;
            break;
        default:
            return -1;
    }

    GPIO_TypeDef *port = _port(pin);
    volatile uint32_t *reg = (pin & 8U) ? &port->CFGHR : &port->CFGLR;
    unsigned shift = (pin & 7U) * 4;
    unsigned state = irq_disable();
    periph_clk_en(APB2, RCC_IOPAEN << index);
    /* For inputs with a pull resistor, OUTDR selects the pull direction. */
    if (mode == GPIO_IN_PD || mode == GPIO_IN_PU) {
        gpio_write(pin, mode == GPIO_IN_PU);
    }
    *reg = (*reg & ~(0xfU << shift)) | (cfg << shift);
    irq_restore(state);
    return 0;
}

bool gpio_read(gpio_t pin)
{
    return (_port(pin)->INDR & _mask(pin)) != 0;
}

void gpio_set(gpio_t pin)
{
    _port(pin)->BSHR = _mask(pin);
}

void gpio_clear(gpio_t pin)
{
    _port(pin)->BCR = _mask(pin);
}

void gpio_toggle(gpio_t pin)
{
    unsigned state = irq_disable();
    gpio_write(pin, !(_port(pin)->OUTDR & _mask(pin)));
    irq_restore(state);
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
