/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_msp430_fr5xx_fr6xx
 * @ingroup     drivers_periph_gpio_ll
 * @{
 *
 * @file
 * @brief       CPU specific part of the Peripheral GPIO Low-Level API for
 *              the MSP430 FR5xx/FR6xx family
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 */

#include "bitarithm.h"
#include "cpu.h"
#include "periph_cpu.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef DOXYGEN /* hide implementation specific details from Doxygen */

/**
 * @brief   Address of the first register of port 1
 */
#define MSP430_FR_PORT_BASE     0x0200U

/**
 * @brief   Compute the address of the given port number
 *
 * Two ports share one 32 byte register block, the odd port the even addresses
 * and the even port the odd ones. Port J is at the location of port 19.
 */
#define MSP430_FR_PORT_ADDR(num) \
    (MSP430_FR_PORT_BASE + (((num) - 1U) >> 1) * 0x20U + (((num) - 1U) & 1U))

#define GPIO_PORT_1     MSP430_FR_PORT_ADDR(1)
#define GPIO_PORT_2     MSP430_FR_PORT_ADDR(2)
#define GPIO_PORT_3     MSP430_FR_PORT_ADDR(3)
#define GPIO_PORT_4     MSP430_FR_PORT_ADDR(4)
#ifdef __MSP430_HAS_PORT5_R__
#  define GPIO_PORT_5   MSP430_FR_PORT_ADDR(5)
#endif
#ifdef __MSP430_HAS_PORT6_R__
#  define GPIO_PORT_6   MSP430_FR_PORT_ADDR(6)
#endif
#ifdef __MSP430_HAS_PORT7_R__
#  define GPIO_PORT_7   MSP430_FR_PORT_ADDR(7)
#endif
#ifdef __MSP430_HAS_PORT8_R__
#  define GPIO_PORT_8   MSP430_FR_PORT_ADDR(8)
#endif
#ifdef __MSP430_HAS_PORT9_R__
#  define GPIO_PORT_9   MSP430_FR_PORT_ADDR(9)
#endif
#ifdef __MSP430_HAS_PORT10_R__
#  define GPIO_PORT_10  MSP430_FR_PORT_ADDR(10)
#endif
#ifdef __MSP430_HAS_PORTJ_R__
#  define GPIO_PORT_19  MSP430_FR_PORT_ADDR(19)   /**< Port J */
#endif

/* MSP430 has bit manipulation instructions that work on memory. E.g.
 * `BIC.B %[mask], @%[ptr]` will implement `*ptr &= ~(mask)` in a single
 * instruction. Same for setting or XORing bits. Hence, the code below
 * may often look like it is missing `irq_disable()` ... `irq_restore()`, but
 * in fact will be atomic due to the MSP430 instruction set. */

static inline uword_t gpio_ll_read(gpio_port_t port)
{
    const msp430_fr_port_t *p = (void *)port;
    return p->IN;
}

static inline uword_t gpio_ll_read_output(gpio_port_t port)
{
    const msp430_fr_port_t *p = (void *)port;
    return p->OD;
}

static inline void gpio_ll_set(gpio_port_t port, uword_t mask)
{
    msp430_fr_port_t *p = (void *)port;
    p->OD |= mask;
}

static inline void gpio_ll_clear(gpio_port_t port, uword_t mask)
{
    msp430_fr_port_t *p = (void *)port;
    p->OD &= ~(mask);
}

static inline void gpio_ll_toggle(gpio_port_t port, uword_t mask)
{
    msp430_fr_port_t *p = (void *)port;
    p->OD ^= mask;
}

static inline void gpio_ll_write(gpio_port_t port, uword_t value)
{
    msp430_fr_port_t *p = (void *)port;
    p->OD = value;
}

static inline gpio_port_t gpio_port(uword_t num)
{
    return MSP430_FR_PORT_ADDR(num);
}

static inline uword_t gpio_port_num(gpio_port_t port)
{
    uword_t offset = port - MSP430_FR_PORT_BASE;
    return ((offset >> 5) << 1) + (offset & 1U) + 1U;
}

static inline gpio_port_t gpio_get_port(gpio_t pin)
{
    return gpio_port(pin >> 8);
}

static inline uint8_t gpio_get_pin_num(gpio_t pin)
{
    return bitarithm_lsb(pin & 0xff);
}

#ifdef MODULE_PERIPH_GPIO_LL_SWITCH_DIR
static inline void gpio_ll_switch_dir_output(gpio_port_t port, uword_t outputs)
{
    msp430_fr_port_t *p = (void *)port;
    p->DIR |= outputs;
}

static inline void gpio_ll_switch_dir_input(gpio_port_t port, uword_t inputs)
{
    msp430_fr_port_t *p = (void *)port;
    p->DIR &= ~(inputs);
}
#endif /* MODULE_PERIPH_GPIO_LL_SWITCH_DIR */

static inline gpio_port_t gpio_port_pack_addr(void *addr)
{
    return (gpio_port_t)addr;
}

static inline void * gpio_port_unpack_addr(gpio_port_t port)
{
    if (port < RAMSTART) {
        return NULL;
    }

    return (void *)port;
}

static inline bool is_gpio_port_num_valid(uint_fast8_t num)
{
    switch (num) {
    case 1:
    case 2:
    case 3:
    case 4:
#ifdef __MSP430_HAS_PORT5_R__
    case 5:
#endif
#ifdef __MSP430_HAS_PORT6_R__
    case 6:
#endif
#ifdef __MSP430_HAS_PORT7_R__
    case 7:
#endif
#ifdef __MSP430_HAS_PORT8_R__
    case 8:
#endif
#ifdef __MSP430_HAS_PORT9_R__
    case 9:
#endif
#ifdef __MSP430_HAS_PORT10_R__
    case 10:
#endif
#ifdef __MSP430_HAS_PORTJ_R__
    case PJ:
#endif
        return true;
    default:
        return false;
    }
}

#endif /* DOXYGEN */

#ifdef __cplusplus
}
#endif

/** @} */
