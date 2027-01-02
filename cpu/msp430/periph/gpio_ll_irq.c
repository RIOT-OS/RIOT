/*
 * SPDX-FileCopyrightText: 2024 Marian Buschsieweke
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_msp430
 * @ingroup     drivers_periph_gpio_ll_irq
 * @{
 *
 * @file
 * @brief       IRQ implementation of the GPIO Low-Level API for MSP430
 *
 * @author      Marian Buschsieweke <marian.buschsieweke@posteo.net>
 *
 * @}
 */

#include <errno.h>
#include <stdbool.h>

#include "compiler_hints.h"
#include "container.h"
#include "periph/gpio_ll.h"
#include "periph/gpio_ll_irq.h"

#define ENABLE_DEBUG 0
#include "debug.h"

/* Ports with IRQ support are numbered consecutively, starting from 1 */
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
#elif defined(PORT3_VECTOR)
#  define ISR_PORTS_NUMOF   3U
#else
#  define ISR_PORTS_NUMOF   2U
#endif
#define PINS_PER_PORT       8U
#define ISR_NUMOF           (ISR_PORTS_NUMOF * PINS_PER_PORT)

struct isr_ctx {
    gpio_ll_cb_t cb;
    void *arg;
};

static struct isr_ctx _isr_ctx[ISR_NUMOF];

static unsigned _idx(uword_t port_num, uint8_t pin)
{
    return (port_num - 1) * PINS_PER_PORT + pin;
}

int gpio_ll_irq(gpio_port_t _port, uint8_t pin, gpio_irq_trig_t trig,
                gpio_ll_cb_t cb, void *arg)
{
    uword_t port_num = gpio_port_num(_port);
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

    msp430_port_irq_t *port = container_of((msp430_port_t *)_port, msp430_port_irq_t, base);

    unsigned idx = _idx(port_num, pin);
    uword_t mask = 1U << pin;

    /* Disable IRQs to avoid race when updating CTX. Relying on compiler to
     * use BIC.B instruction to implement this, which is inherently atomic. */
    port->IE &= ~mask;
    _isr_ctx[idx].cb = cb;
    _isr_ctx[idx].arg = arg;

    /* Configuring interrupt edge select. Relying on atomic BIS.B and BIC.B
     * instructions used by the compiler */
    port->IES &= ~mask;
    if (trig == GPIO_TRIGGER_EDGE_FALLING) {
        port->IES |= mask;
    }

    /* Clear pending IRQs, relying on atomic BIC.B instruction used by the
     * compiler. */
    port->IFG &= ~mask;

    /* Finally, enabling the IRQ, relying on atomic BIS.B instruction used by
     * the compiler */
    port->IE |= mask;

    return 0;
}

/* It appears that disabling the interrupt in IE does not only mask IRQs,
 * but disables the IRQ edge detector hardware completely. Hence, IRQs
 * that came in while masked will not trigger after unmasking, as the
 * API would expect. For this reason, we don't provide gpio_ll_irq_unmask() but
 * only gpio_ll_irq_unmask_and_clear().
 */
void gpio_ll_irq_mask(gpio_port_t _port, uint8_t pin)
{
    msp430_port_irq_t *port = container_of((msp430_port_t *)_port, msp430_port_irq_t, base);
    port->IE &= ~(1U << pin);
}

void gpio_ll_irq_unmask_and_clear(gpio_port_t _port, uint8_t pin)
{
    msp430_port_irq_t *port = container_of((msp430_port_t *)_port, msp430_port_irq_t, base);
    uword_t mask = 1U << pin;
    /* We clear IFG anyway despite bits in IFG not getting set without IE, a
     * call may rely on this function clearing IRQs while already unmasked. */
    port->IFG &= ~mask;
    port->IE |= mask;
}

static void _isr_handler(msp430_port_irq_t *port, int ctx)
{
    for (unsigned i = 0; i < PINS_PER_PORT; i++) {
        unsigned mask = 1U << i;
        if ((port->IE & mask) && (port->IFG & mask)) {
            port->IFG &= ~mask;
            _isr_ctx[i + ctx].cb(_isr_ctx[i + ctx].arg);
        }
    }
}

#define GPIO_ISR(num)                                           \
    ISR(PORT ## num ## _VECTOR, isr_port ## num)                \
    {                                                           \
        __enter_isr();                                          \
        _isr_handler(&PORT_ ## num, _idx(num, 0));              \
        __exit_isr();                                           \
    }

GPIO_ISR(1)
GPIO_ISR(2)
#if ISR_PORTS_NUMOF >= 3
GPIO_ISR(3)
#endif
#if ISR_PORTS_NUMOF >= 4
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
