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
 * @brief   GPIO port registers of the MSP430 FR5xx/FR6xx family
 *
 * Two 8 bit ports (e.g. P1 and P2) share a 16 bit register set (e.g. PA).
 * The odd port uses the low byte of each 16 bit register, the even port the
 * high byte. Hence, all 8 bit registers of a port are 2 bytes apart and a
 * pointer to the first register of an even port is just the pointer of the
 * odd port incremented by one.
 *
 * @note    Not all ports provide all registers. E.g. only ports with IRQ
 *          support have the IES, IE, and IFG registers and port J has no
 *          IRQ support at all.
 */
typedef struct {
    REG8    IN;             /**< input data */
    uint8_t _padding0;      /**< other port */
    REG8    OD;             /**< output data */
    uint8_t _padding1;      /**< other port */
    REG8    DIR;            /**< pin direction */
    uint8_t _padding2;      /**< other port */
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
} msp430_fr_port_t;

#ifdef __cplusplus
}
#endif

/** @} */
