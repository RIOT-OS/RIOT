/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_msp430_fr5xx_fr6xx
 * @ingroup     drivers_periph_gpio_ll_irq
 * @{
 *
 * @file
 * @brief       IRQ implementation of the GPIO Low-Level API for the MSP430
 *              FR5xx/FR6xx family
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 *
 * @}
 */

#include <errno.h>
#include <stdbool.h>

#include "compiler_hints.h"
#include "periph/gpio_ll.h"
#include "periph/gpio_ll_irq.h"

#define ENABLE_DEBUG 0
#include "debug.h"

#define PINS_PER_PORT       8U

/* All ports with IRQ support are numbered consecutively starting from 1 */
#if defined(PORT8_VECTOR)
#  define ISR_PORTS_NUMOF   8U
#elif defined(PORT7_VECTOR)
#  define ISR_PORTS_NUMOF   7U
#elif defined(PORT6_VECTOR)
#  define ISR_PORTS_NUMOF   6U
#elif defined(PORT5_VECTOR)
#  define ISR_PORTS_NUMOF   5U
#elif defined(PORT4_VECTOR)
#  define ISR_PORTS_NUMOF   4U
#else
#  define ISR_PORTS_NUMOF   2U
#endif

#define ISR_NUMOF           (ISR_PORTS_NUMOF * PINS_PER_PORT)

struct isr_ctx {
    gpio_ll_cb_t cb;
    void *arg;
};

static struct isr_ctx _isr_ctx[ISR_NUMOF];

int gpio_ll_irq(gpio_port_t port, uint8_t pin, gpio_irq_trig_t trig,
                gpio_ll_cb_t cb, void *arg)
{
    uword_t port_num = gpio_port_num(port);

    if (unlikely((port_num > ISR_PORTS_NUMOF) || (port_num == 0))) {
        DEBUG_PUTS("[gpio_ll_irq] GPIO port without IRQ support used");
        return -ENOTSUP;
    }

    switch (trig) {
    case GPIO_TRIGGER_EDGE_RISING:
    case GPIO_TRIGGER_EDGE_FALLING:
        break;
    default:
        DEBUG_PUTS("[gpio_ll_irq] unsupported trigger used");
        return -ENOTSUP;
    }

    msp430_fr_port_t *p = (void *)port;
    unsigned idx = (port_num - 1) * PINS_PER_PORT + pin;
    uword_t mask = 1U << pin;

    /* Disable IRQs to avoid race when updating CTX. Relying on compiler to
     * use BIC.B instruction to implement this, which is inherently atomic. */
    p->IE &= ~mask;
    _isr_ctx[idx].cb = cb;
    _isr_ctx[idx].arg = arg;

    /* Configuring interrupt edge select. Note: Changing PxIES may set the
     * corresponding IRQ flag, so this has to be done before clearing it. */
    if (trig == GPIO_TRIGGER_EDGE_FALLING) {
        p->IES |= mask;
    }
    else {
        p->IES &= ~mask;
    }

    /* Clear pending IRQs and enable the IRQ, relying on atomic BIC.B and
     * BIS.B instructions used by the compiler. */
    p->IFG &= ~mask;
    p->IE |= mask;

    return 0;
}

void gpio_ll_irq_mask(gpio_port_t port, uint8_t pin)
{
    msp430_fr_port_t *p = (void *)port;

    p->IE &= ~(1U << pin);
}

/* IRQ flags are not set while the IRQ is masked. Hence, unmasking without
 * clearing is not provided, only gpio_ll_irq_unmask_and_clear(). */
void gpio_ll_irq_unmask_and_clear(gpio_port_t port, uint8_t pin)
{
    msp430_fr_port_t *p = (void *)port;
    uword_t mask = 1U << pin;

    p->IFG &= ~mask;
    p->IE |= mask;
}

static void _isr_handler(uword_t port_num)
{
    msp430_fr_port_t *p = (void *)gpio_port(port_num);
    struct isr_ctx *ctx = &_isr_ctx[(port_num - 1) * PINS_PER_PORT];
    uint8_t pending = p->IFG & p->IE;

    for (unsigned i = 0; i < PINS_PER_PORT; i++) {
        uint8_t mask = 1U << i;
        if (pending & mask) {
            p->IFG &= ~mask;
            ctx[i].cb(ctx[i].arg);
        }
    }
}

#define GPIO_ISR(num)                                   \
        ISR(PORT ## num ## _VECTOR, isr_port ## num)    \
        {                                               \
            __enter_isr();                              \
            _isr_handler(num);                          \
            __exit_isr();                               \
        }

GPIO_ISR(1)
GPIO_ISR(2)
#if ISR_PORTS_NUMOF >= 4
GPIO_ISR(3)
GPIO_ISR(4)
#endif
#if ISR_PORTS_NUMOF >= 5
GPIO_ISR(5)
#endif
#if ISR_PORTS_NUMOF >= 6
GPIO_ISR(6)
#endif
#if ISR_PORTS_NUMOF >= 7
GPIO_ISR(7)
#endif
#if ISR_PORTS_NUMOF >= 8
GPIO_ISR(8)
#endif
