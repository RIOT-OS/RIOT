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
 * @brief       Clock System (CS) definitions of the MSP430 FR5xx/FR6xx family
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 */

#include <stdint.h>

#include "compiler_hints.h"
#include "cpu.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Possible clock sources to generate the main clock from
 */
typedef enum {
    /**
     * @brief   Low frequency crystal (LFXT), typically a 32.768 kHz watch
     *          crystal
     *
     * @note    Falls back to @ref MAIN_CLOCK_SOURCE_VLOCLK if no LFXT is
     *          present
     */
    MAIN_CLOCK_SOURCE_LFXTCLK   = SELM__LFXTCLK,
    MAIN_CLOCK_SOURCE_VLOCLK    = SELM__VLOCLK,     /**< ~10 kHz internal very-low-power oscillator */
    MAIN_CLOCK_SOURCE_LFMODCLK  = SELM__LFMODCLK,   /**< MODCLK divided by 128 (~39 kHz) */
    MAIN_CLOCK_SOURCE_DCOCLK    = SELM__DCOCLK,     /**< Digitally controlled oscillator */
    MAIN_CLOCK_SOURCE_MODCLK    = SELM__MODCLK,     /**< ~5 MHz internal module oscillator */
} msp430_main_clock_source_t;

/**
 * @brief   Possible clock sources to generate the submain clock from
 */
typedef enum {
    /**
     * @brief   Low frequency crystal (LFXT), typically a 32.768 kHz watch
     *          crystal
     *
     * @note    Falls back to @ref SUBMAIN_CLOCK_SOURCE_VLOCLK if no LFXT is
     *          present
     */
    SUBMAIN_CLOCK_SOURCE_LFXTCLK    = SELS__LFXTCLK,
    SUBMAIN_CLOCK_SOURCE_VLOCLK     = SELS__VLOCLK,     /**< ~10 kHz internal very-low-power oscillator */
    SUBMAIN_CLOCK_SOURCE_LFMODCLK   = SELS__LFMODCLK,   /**< MODCLK divided by 128 (~39 kHz) */
    SUBMAIN_CLOCK_SOURCE_DCOCLK     = SELS__DCOCLK,     /**< Digitally controlled oscillator */
    SUBMAIN_CLOCK_SOURCE_MODCLK     = SELS__MODCLK,     /**< ~5 MHz internal module oscillator */
} msp430_submain_clock_source_t;

/**
 * @brief   Possible clock sources to generate the auxiliary clock from
 */
typedef enum {
    /**
     * @brief   Low frequency crystal (LFXT), typically a 32.768 kHz watch
     *          crystal
     *
     * @note    Falls back to @ref AUXILIARY_CLOCK_SOURCE_VLOCLK if no LFXT is
     *          present
     */
    AUXILIARY_CLOCK_SOURCE_LFXTCLK  = SELA__LFXTCLK,
    AUXILIARY_CLOCK_SOURCE_VLOCLK   = SELA__VLOCLK,     /**< ~10 kHz internal very-low-power oscillator */
    AUXILIARY_CLOCK_SOURCE_LFMODCLK = SELA__LFMODCLK,   /**< MODCLK divided by 128 (~39 kHz) */
} msp430_auxiliary_clock_source_t;

/**
 * @brief   Clock dividers for the main, submain, and auxiliary clock
 *
 * The values match the encoding of the DIVM, DIVS, and DIVA fields in the
 * CSCTL3 register (prior to shifting them in place).
 */
typedef enum {
    CLOCK_DIVIDE_BY_1   = 0,    /**< Divide the clock by 1 */
    CLOCK_DIVIDE_BY_2   = 1,    /**< Divide the clock by 2 */
    CLOCK_DIVIDE_BY_4   = 2,    /**< Divide the clock by 4 */
    CLOCK_DIVIDE_BY_8   = 3,    /**< Divide the clock by 8 */
    CLOCK_DIVIDE_BY_16  = 4,    /**< Divide the clock by 16 */
    CLOCK_DIVIDE_BY_32  = 5,    /**< Divide the clock by 32 */
} msp430_clock_divider_t;

/**
 * @brief   MSP430 FR5xx/FR6xx Clock System (CS) Parameters
 *
 * @details This structure is optimized for readability under the assumption
 *          that its values are readily available compile time constants.
 *          Hence, accesses to the structure will be fully optimized out by
 *          a decent optimizing compiler.
 *
 * Boards are expected to declare the parameters in their `periph_conf.h` as
 * `static const msp430_clock_params_t clock_params;`.
 *
 * @note    The high frequency crystal oscillator (HFXT) is not supported yet.
 */
typedef struct {
    /**
     * @brief   The frequency to run the DCO at in Hz
     *
     * The DCO of the FR5xx/FR6xx family is factory trimmed to a fixed set of
     * frequencies: 1 MHz, 2.67 MHz, 3.33 MHz, 4 MHz, 5.33 MHz, 6.67 MHz,
     * 8 MHz, 16 MHz, 21 MHz, and 24 MHz. Use the constants as given in
     * @ref msp430_dco_freq_t. Which frequencies are valid as main clock
     * depends on the MCU, e.g. the MSP430FR5994 runs at up to 16 MHz.
     */
    uint32_t target_dco_frequency;
    /**
     * @brief   The frequency of the LFXT crystal in Hz
     *
     * Either 32768 (a watch crystal is connected) or 0 (no crystal is
     * connected).
     */
    uint32_t lfxt_frequency;
    /**
     * @brief   The clock source to select for the main clock
     *
     * @details This is the clock the CPU will run at
     */
    msp430_main_clock_source_t main_clock_source;
    /**
     * @brief   The clock source to select for the submain clock
     *
     * @details This is the clock high speed peripherals will run at
     */
    msp430_submain_clock_source_t submain_clock_source;
    /**
     * @brief   The clock source to select for the auxiliary clock
     *
     * @details This is the clock low speed peripherals will run at
     */
    msp430_auxiliary_clock_source_t auxiliary_clock_source;
    msp430_clock_divider_t main_clock_divider;      /**< Divider of the main clock */
    msp430_clock_divider_t submain_clock_divider;   /**< Divider of the submain clock */
    msp430_clock_divider_t auxiliary_clock_divider; /**< Divider of the auxiliary clock */
} msp430_clock_params_t;

/**
 * @brief   Factory trimmed DCO frequencies
 */
typedef enum {
    MSP430_DCO_FREQ_1MHZ    = 1000000,  /**< 1 MHz */
    MSP430_DCO_FREQ_2_67MHZ = 2666667,  /**< 2.67 MHz */
    MSP430_DCO_FREQ_3_33MHZ = 3333333,  /**< 3.33 MHz */
    MSP430_DCO_FREQ_4MHZ    = 4000000,  /**< 4 MHz */
    MSP430_DCO_FREQ_5_33MHZ = 5333333,  /**< 5.33 MHz */
    MSP430_DCO_FREQ_6_67MHZ = 6666667,  /**< 6.67 MHz */
    MSP430_DCO_FREQ_8MHZ    = 8000000,  /**< 8 MHz */
    MSP430_DCO_FREQ_16MHZ   = 16000000, /**< 16 MHz */
    MSP430_DCO_FREQ_21MHZ   = 21000000, /**< 21 MHz */
    MSP430_DCO_FREQ_24MHZ   = 24000000, /**< 24 MHz */
} msp430_dco_freq_t;

/**
 * @brief   Get the configured main clock frequency
 */
uint32_t PURE msp430_main_clock_freq(void);

#ifdef __cplusplus
}
#endif

/** @} */
