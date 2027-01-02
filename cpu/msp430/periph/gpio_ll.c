/*
 * SPDX-FileCopyrightText: 2024 Marian Buschsieweke
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_msp430
 * @ingroup     drivers_periph_gpio_ll
 * @{
 *
 * @file
 * @brief       Peripheral GPIO Low-Level API implementation for the MSP430 GPIO peripheral
 *
 * @author      Marian Buschsieweke <marian.buschsieweke@posteo.net>
 *
 * @}
 */

#include <errno.h>
#include <stdbool.h>

#include "container.h"
#include "periph/gpio_ll.h"

#if defined(CPU_FAM_MSP430_FR5XX_FR6XX)
/* On the MSP430 FR5xx/FR6xx family, two 8 bit ports are combined into one 16
 * bit port with interleaved registers. The 16 bit ports are 0x20 bytes
 * apart. */
#  define PORT_PAIR_STRIDE  0x20U

gpio_port_t gpio_port(uword_t num)
{
    if (!is_gpio_port_num_valid(num)) {
        return 0;
    }

    num--;
    return (gpio_port_t)&PORT_1.base + (num >> 1) * PORT_PAIR_STRIDE + (num & 1);
}

uword_t gpio_port_num(gpio_port_t port)
{
    uword_t offset = port - (gpio_port_t)&PORT_1.base;
    uword_t num = ((offset / PORT_PAIR_STRIDE) << 1) + (offset & 1) + 1;

    if ((offset & (PORT_PAIR_STRIDE - 2)) || !is_gpio_port_num_valid(num)) {
        return 0;
    }

    return num;
}
#else
gpio_port_t gpio_port(uword_t num)
{
    switch (num) {
    case 1:
        return (gpio_port_t)&PORT_1.base;
    case 2:
        return (gpio_port_t)&PORT_2.base;
    case 3:
        return (gpio_port_t)&PORT_3.base;
    case 4:
        return (gpio_port_t)&PORT_4.base;
    case 5:
        return (gpio_port_t)&PORT_5.base;
    case 6:
        return (gpio_port_t)&PORT_6.base;
    default:
        return 0;
    }
}

uword_t gpio_port_num(gpio_port_t port)
{
    /* we need to hard-code the values here to have constant initializers in
     * the look-up table :-/ */
    static const uint8_t map[] = {
        0x20, /* == GPIO_PORT_1 */
        0x28, /* == GPIO_PORT_2 */
        0x10, /* == GPIO_PORT_3 */
        0x1C, /* == GPIO_PORT_4 */
        0x30, /* == GPIO_PORT_5 */
        0x34, /* == GPIO_PORT_6 */
#if CPU_FAM_MSP430_F2XX_G2XX
        0x38, /* == GPIO_PORT_7 */
        0x39, /* == GPIO_PORT_8 */
#endif
    };

    for (unsigned i = 0; i < ARRAY_SIZE(map); i++) {
        if (port == (gpio_port_t)map[i]) {
            return i + 1;
        }
    }
    return 0;
}
#endif

#if defined(CPU_FAM_MSP430_F2XX_G2XX) || defined(CPU_FAM_MSP430_FR5XX_FR6XX)
#  define HAS_PULL_RESISTORS    1
#else
#  define HAS_PULL_RESISTORS    0
#endif

#if defined(CPU_FAM_MSP430_F2XX_G2XX)
static volatile uint8_t *_ren_reg(gpio_port_t port)
{
    unsigned port_num = gpio_port_num(port);
    volatile uint8_t *ren_reg;

    switch (port_num) {
    case 1:
        ren_reg = &PORT_1.REN;
        break;
    case 2:
        ren_reg = &PORT_2.REN;
        break;
    default:
        ren_reg = &P3REN;
        ren_reg += (port_num - 3);
    }

    return ren_reg;
}
#endif

#if defined(CPU_FAM_MSP430_FR5XX_FR6XX)
static volatile uint8_t *_ren_reg(gpio_port_t port)
{
    /* the REN register is at the same offset for all ports */
    msp430_port_noirq_t *p = container_of((msp430_port_t *)port,
                                          msp430_port_noirq_t, base);

    return &p->REN;
}
#endif

#if HAS_PULL_RESISTORS
static void _set_pull(gpio_port_t port, uword_t mask, bool enable)
{
    volatile uint8_t *ren_reg = _ren_reg(port);

    if (enable) {
        *ren_reg |= mask;
    }
    else {
        *ren_reg &= ~(mask);
    }
}

static bool _get_pull(gpio_port_t port, uword_t mask)
{
    return *_ren_reg(port) & mask;
}
#endif

int gpio_ll_init(gpio_port_t port, uint8_t pin, gpio_conf_t conf)
{
    msp430_port_t *p = (void *)port;

    if (!HAS_PULL_RESISTORS && (conf.pull != GPIO_FLOATING)) {
        return -ENOTSUP;
    }

    switch (conf.state) {
    case GPIO_INPUT:
    case GPIO_OUTPUT_PUSH_PULL:
        break;
    default:
        return -ENOTSUP;
    }

    uword_t mask = 1U << pin;
    bool initial_value = conf.initial_value;

#if HAS_PULL_RESISTORS
    switch (conf.pull) {
    default:
        return -ENOTSUP;
    case GPIO_FLOATING:
        _set_pull(port, mask, false);
        break;
    case GPIO_PULL_UP:
        _set_pull(port, mask, true);
        initial_value = true;
        break;
    case GPIO_PULL_DOWN:
        _set_pull(port, mask, true);
        initial_value = false;
        break;
    }
#endif

    if (initial_value) {
        gpio_ll_set(port, mask);
    }
    else {
        gpio_ll_clear(port, mask);
    }

    if (conf.state == GPIO_OUTPUT_PUSH_PULL) {
        /* No need to disable IRQs, the BIS.B instruction is atomically */
        p->DIR |= mask;
    }
    else {
        /* No need to disable IRQs, the BIC.B instruction is atomically */
        p->DIR &= ~mask;
    }

    return 0;
}

gpio_conf_t gpio_ll_query_conf(gpio_port_t port, uint8_t pin)
{
    msp430_port_t *p = (void *)port;
    uword_t mask = 1U << pin;
    gpio_conf_t result = { 0 };
    if (p->DIR & mask) {
        result.state = GPIO_OUTPUT_PUSH_PULL;
        result.initial_value = gpio_ll_read_output(port) & mask;
    }
    else {
        result.state = GPIO_INPUT;
        result.initial_value = gpio_ll_read(port) & mask;
#if HAS_PULL_RESISTORS
        if (_get_pull(port, mask)) {
            if (gpio_ll_read_output(port) & mask) {
                result.pull = GPIO_PULL_UP;
            }
            else {
                result.pull = GPIO_PULL_DOWN;
            }
        }
#endif
    }

    return result;
}

#if defined(CPU_FAM_MSP430_FR5XX_FR6XX)
void msp430_gpio_set_function(gpio_t pin, msp430_gpio_func_t func)
{
    gpio_port_t port = gpio_get_port(pin);

    if (port == 0) {
        return;
    }

    msp430_port_noirq_t *p = container_of((msp430_port_t *)port,
                                          msp430_port_noirq_t, base);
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
#endif
