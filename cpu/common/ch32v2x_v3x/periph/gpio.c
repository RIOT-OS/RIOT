/*
 * SPDX-FileCopyrightText: 2026 Klim Evdokimov <klimevdokimov@mail.ru>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup         cpu_common_ch32v2x_v3x
 * @brief           CH32V20x and CH32V30x GPIO driver
 * 
 * @author          Klim Evdokimov <klimevdokimov@mail.ru>
 */

#include <assert.h>

#include "container.h"
#include "irq.h"
#include "periph/gpio.h"
#ifdef MODULE_PERIPH_GPIO_IRQ
#include "pfic.h"
#endif

static GPIO_TypeDef *const _ports[] = {
    GPIOA, GPIOB, GPIOC, GPIOD,
#ifdef GPIOE
    GPIOE,
#endif
};

static inline bool _valid(gpio_t pin)
{
    return (pin >> 8) < ARRAY_SIZE(_ports) && (pin & 0xff) < 16;
}

static inline GPIO_TypeDef *_port(gpio_t pin)
{
    assert(_valid(pin));
    return _ports[pin >> 8];
}

static inline uint32_t _mask(gpio_t pin)
{
    return 1U << (pin & 0xf);
}

int gpio_init(gpio_t pin, gpio_mode_t mode)
{
    unsigned index = pin >> 8;
    if (!_valid(pin)) {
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

#ifdef MODULE_PERIPH_GPIO_IRQ
/* EXTI line n can be connected to only one port's pin n at a time. */
static gpio_isr_ctx_t _ctx[16];

static bool _exti_matches(gpio_t pin)
{
    unsigned line = pin & 0xf;
    unsigned shift = (line % 4) * 4;
    return _ctx[line].cb && ((AFIO->EXTICR[line / 4] >> shift) & 0xf) == (pin >> 8);
}

static unsigned _exti_irq(unsigned line)
{
    if (line < 5) {
        return EXTI0_IRQn + line;
    }
    return (line < 10) ? EXTI9_5_IRQn : EXTI15_10_IRQn;
}

static void _isr(unsigned irq)
{
    unsigned first, last;
    if (irq == EXTI9_5_IRQn) {
        first = 5;
        last = 9;
    }
    else if (irq == EXTI15_10_IRQn) {
        first = 10;
        last = 15;
    }
    else {
        first = last = irq - EXTI0_IRQn;
    }

    for (unsigned line = first; line <= last; ++line) {
        uint32_t mask = 1U << line;
        if (EXTI->INTFR & EXTI->INTENR & mask) {
            /* Write one to clear only this line before the callback. */
            EXTI->INTFR = mask;
            if (_ctx[line].cb) {
                _ctx[line].cb(_ctx[line].arg);
            }
        }
    }
}

int gpio_init_int(gpio_t pin, gpio_mode_t mode, gpio_flank_t flank,
                  gpio_cb_t cb, void *arg)
{
    if (!_valid(pin) || !cb ||
        (mode != GPIO_IN && mode != GPIO_IN_PU && mode != GPIO_IN_PD) ||
        (flank != GPIO_RISING && flank != GPIO_FALLING && flank != GPIO_BOTH)) {
        return -1;
    }

    unsigned line = pin & 0xf;
    uint32_t mask = _mask(pin);
    unsigned state = irq_disable();
    if ((EXTI->INTENR & mask) && !_exti_matches(pin)) {
        irq_restore(state);
        return -1;
    }

    EXTI->INTENR &= ~mask;
    gpio_init(pin, mode);
    periph_clk_en(APB2, RCC_AFIOEN);
    volatile uint32_t *reg = &AFIO->EXTICR[line / 4];
    unsigned shift = (line % 4) * 4;
    *reg = (*reg & ~(0xfU << shift)) | ((pin >> 8) << shift);

    EXTI->EVENR &= ~mask;
    EXTI->RTENR = (EXTI->RTENR & ~mask) | ((flank == GPIO_FALLING) ? 0 : mask);
    EXTI->FTENR = (EXTI->FTENR & ~mask) | ((flank == GPIO_RISING) ? 0 : mask);
    _ctx[line] = (gpio_isr_ctx_t){ .cb = cb, .arg = arg };

    unsigned irq = _exti_irq(line);
    pfic_set_handler(irq, _isr);
    pfic_enable_interrupt(irq, 0);
    EXTI->INTFR = mask;
    EXTI->INTENR |= mask;
    irq_restore(state);
    return 0;
}

void gpio_irq_enable(gpio_t pin)
{
    unsigned state = irq_disable();
    uint32_t mask = _mask(pin);
    if (_valid(pin) && _exti_matches(pin) && !(EXTI->INTENR & mask)) {
        /* Discard edges received while the line was masked. */
        EXTI->INTFR = mask;
        EXTI->INTENR |= mask;
    }
    irq_restore(state);
}

void gpio_irq_disable(gpio_t pin)
{
    unsigned state = irq_disable();
    if (_valid(pin) && _exti_matches(pin)) {
        /* Other lines may still need the same PFIC vector. */
        EXTI->INTENR &= ~_mask(pin);
    }
    irq_restore(state);
}
#endif /* MODULE_PERIPH_GPIO_IRQ */
