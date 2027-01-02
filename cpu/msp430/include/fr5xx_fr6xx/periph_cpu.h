/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_msp430_fr5xx_fr6xx
 * @{
 *
 * @file
 * @brief           CPU specific definitions for internal peripheral handling
 *
 * @author          Christopher Büchse <christopher.buechse@tuhh.de>
 */

#include <stdbool.h>

#include "clock_cs.h"
#include "periph_cpu_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Additional GPIO ports of the FR5xx/FR6xx family
 */
enum {
    P7 = 7,                 /**< PORT 7 */
    P8 = 8,                 /**< PORT 8 */
    P9 = 9,                 /**< PORT 9 */
    P10 = 10,               /**< PORT 10 */
    /**
     * @brief   PORT J
     *
     * Port J is located in the address space where port 19 would be, if
     * ports would continue to be numbered linearly. Using 19 as number allows
     * to compute the address of a port using the same formula for all ports.
     */
    PJ = 19,
};

/**
 * @name    GPIO port register maps
 *
 * @details The addresses will be provided by the linker script using the
 *          vendor files. Whether the interrupt registers of a port exist
 *          depends on the MCU, see `PORTn_VECTOR` in the vendor header.
 * @{
 */
extern msp430_port_irq_t PORT_1;    /**< Register map of GPIO PORT 1 */
extern msp430_port_irq_t PORT_2;    /**< Register map of GPIO PORT 2 */
extern msp430_port_irq_t PORT_3;    /**< Register map of GPIO PORT 3 */
extern msp430_port_irq_t PORT_4;    /**< Register map of GPIO PORT 4 */
extern msp430_port_irq_t PORT_5;    /**< Register map of GPIO PORT 5 */
extern msp430_port_irq_t PORT_6;    /**< Register map of GPIO PORT 6 */
extern msp430_port_irq_t PORT_7;    /**< Register map of GPIO PORT 7 */
extern msp430_port_irq_t PORT_8;    /**< Register map of GPIO PORT 8 */
extern msp430_port_irq_t PORT_9;    /**< Register map of GPIO PORT 9 */
extern msp430_port_irq_t PORT_10;   /**< Register map of GPIO PORT 10 */
extern msp430_port_noirq_t PORT_J;  /**< Register map of GPIO PORT J */
/** @} */

/**
 * @brief   Selection of the GPIO function
 *
 * The FR5xx/FR6xx family has two function select registers (`PxSEL0` and
 * `PxSEL1`), allowing up to three peripheral functions per pin in addition to
 * the plain GPIO function. Which peripheral is connected in which function is
 * documented in the "Input/Output Diagrams" section of the device datasheet.
 */
typedef enum {
    MSP430_GPIO_FUNC_GPIO       = 0,    /**< PxSEL1 = 0, PxSEL0 = 0 */
    MSP430_GPIO_FUNC_PRIMARY    = 1,    /**< PxSEL1 = 0, PxSEL0 = 1 */
    MSP430_GPIO_FUNC_SECONDARY  = 2,    /**< PxSEL1 = 1, PxSEL0 = 0 */
    MSP430_GPIO_FUNC_TERTIARY   = 3,    /**< PxSEL1 = 1, PxSEL0 = 1 */
} msp430_gpio_func_t;

/**
 * @brief   Select the function of the given GPIO pin
 *
 * @param[in] pin       pin to configure
 * @param[in] func      function to select
 */
void msp430_gpio_set_function(gpio_t pin, msp430_gpio_func_t func);

/**
 * @brief   MSP430 FR5xx/FR6xx UART configuration
 *
 * Which pins are connected to which eUSCI_A instance in which pin function is
 * device specific and can be looked up in the "Input/Output Diagrams" section
 * of the datasheet.
 */
typedef struct {
    msp430_eusci_a_t *dev;      /**< The eUSCI_A instance to use */
    gpio_t rxd;                 /**< RXD pin */
    gpio_t txd;                 /**< TXD pin */
    msp430_gpio_func_t func;    /**< Function to select on the RXD and TXD pins */
} uart_conf_t;

#ifdef __cplusplus
}
#endif

/** @} */
