/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_msp430_fr5xx_fr6xx
 * @{
 *
 * @file
 * @brief       Cortex CMSIS style definition of MSP430 FR5xx/FR6xx registers
 *
 * @todo        This file is incomplete, only registers used by RIOT's drivers
 *              are listed.
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 */

#include <stdint.h>

#include "msp430_regs_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Lowest address of the RAM, peripherals are below
 *
 * @note    The peripheral address space ends at 0x0FFF on the MSP430
 *          FR5xx/FR6xx family, followed by the BSL ROM, the information
 *          memory and finally the RAM. Any GPIO port (including memory
 *          mapped I/O expanders) will be located below this address.
 */
#define RAMSTART            0x1000

/**
 * @brief   Common MSP GPIO Port Registers
 *
 * Two 8 bit ports (e.g. P1 and P2) share a 16 bit register set (e.g. PA).
 * The odd port uses the low byte of each 16 bit register, the even port the
 * high byte. Hence, the register maps of the two ports are interleaved and
 * the one of the even port starts one byte after the one of the odd port.
 */
typedef struct {
    REG8    IN;             /**< input data */
    uint8_t _padding0;      /**< other port */
    REG8    OD;             /**< output data */
    uint8_t _padding1;      /**< other port */
    REG8    DIR;            /**< pin direction */
    uint8_t _padding2;      /**< other port */
} msp430_port_t;

/**
 * @brief   GPIO port without interrupt functionality (e.g. port J)
 */
typedef struct {
    msp430_port_t base;     /**< common GPIO port registers */
    REG8    REN;            /**< pull resistor enable */
    uint8_t _padding3[3];   /**< other port and reserved */
    REG8    SEL0;           /**< function select 0 */
    uint8_t _padding4;      /**< other port */
    REG8    SEL1;           /**< function select 1 */
} msp430_port_noirq_t;

/**
 * @brief   GPIO port with interrupt functionality (e.g. ports 1 to 8 on
 *          the MSP430FR5994)
 */
typedef struct {
    msp430_port_t base;     /**< common GPIO port registers */
    REG8    REN;            /**< pull resistor enable */
    uint8_t _padding3[3];   /**< other port and reserved */
    REG8    SEL0;           /**< function select 0 */
    uint8_t _padding4;      /**< other port */
    REG8    SEL1;           /**< function select 1 */
    uint8_t _padding5[9];   /**< other port, PxIV (odd port) and reserved */
    REG8    SELC;           /**< complement selection */
    uint8_t _padding6;      /**< other port */
    REG8    IES;            /**< interrupt edge select */
    uint8_t _padding7;      /**< other port */
    REG8    IE;             /**< interrupt enable */
    uint8_t _padding8;      /**< other port */
    REG8    IFG;            /**< interrupt flag */
} msp430_port_irq_t;

/**
 * @brief   Enhanced Universal Serial Communication Interface Type A
 *          (eUSCI_A) Registers
 */
typedef struct {
    REG16   CTLW0;          /**< control word 0 */
    REG16   CTLW1;          /**< control word 1 */
    uint16_t _reserved0;    /**< reserved */
    REG16   BRW;            /**< baud rate control word */
    REG16   MCTLW;          /**< modulation control word */
    REG16   STATW;          /**< status word */
    REG16   RXBUF;          /**< receive buffer */
    REG16   TXBUF;          /**< transmit buffer */
    REG16   ABCTL;          /**< auto baud rate control */
    REG16   IRCTL;          /**< IrDA control word */
    uint16_t _reserved1[3]; /**< reserved */
    REG16   IE;             /**< interrupt enable */
    REG16   IFG;            /**< interrupt flags */
    REG16   IV;             /**< interrupt vector */
} msp430_eusci_a_t;

/**
 * @name    Typing of base register objects
 *
 * @details Provided by the linker script
 * @{
 */
extern msp430_eusci_a_t EUSCI_A0;   /**< eUSCI_A0 register map */
extern msp430_eusci_a_t EUSCI_A1;   /**< eUSCI_A1 register map */
extern msp430_eusci_a_t EUSCI_A2;   /**< eUSCI_A2 register map */
extern msp430_eusci_a_t EUSCI_A3;   /**< eUSCI_A3 register map */
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
