/*
 * SPDX-FileCopyrightText: 2015 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_msp430_x1xx
 * @{
 *
 * @file
 * @brief           CPU specific definitions for internal peripheral handling
 *
 * @author          Hauke Petersen <hauke.petersen@fu-berlin.de>
 */

#include <stdbool.h>

#include "bitarithm.h"
#include "compiler_hints.h"
#include "cpu.h"
#include "msp430_regs.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Define a custom type for GPIO pins
 * @{
 */
#define HAVE_GPIO_T
typedef uint16_t gpio_t;
/** @} */

/**
 * @brief   Definition of a fitting UNDEF value
 */
#define GPIO_UNDEF          (0xffff)

/**
 * @brief   Mandatory function for defining a GPIO pins
 */
#define GPIO_PIN(x, y)      ((gpio_t)(((x & 0xff) << 8) | (1 << (y & 0x07))))

/**
 * @brief   No support for HW chip select...
 */
#define SPI_HWCS(x)         (SPI_CS_UNDEF)

/**
 * @brief   The MSP430 timer peripheral can have up to 8 channels
 *
 * @note    The actual number of channels should be queried per timer, as
 *          timers have either 7 or 3 capture/compare channels; typically both
 *          variants are present in the same MCU. This is the highest number
 *          of channels supported, e.g. useful for "worst case" static memory
 *          allocation.
 */
#define TIMER_CHANNEL_NUMOF 7

/**
 * @brief   Lowest address of the RAM, peripherals are below
 */
#ifndef RAMSTART
#  define RAMSTART  0x200
#endif

/**
 * @name    Override flank selection values
 * @{
 */
#define HAVE_GPIO_FLANK_T       /**< MSP430 has a custom gpio_flank_t */
/**
 * @brief   Enumeration of supported GPIO flanks
 */
typedef enum {
    GPIO_FALLING = 0xff,        /**< emit interrupt on falling flank */
    GPIO_RISING  = 0x00,        /**< emit interrupt on rising flank */
    GPIO_BOTH    = 0xab         /**< not supported -> random value*/
} gpio_flank_t;
/** @} */

/**
 * @brief   Available ports on MSP430 platforms
 */
enum {
    P1 = 1,                 /**< PORT 1 */
    P2 = 2,                 /**< PORT 2 */
    P3 = 3,                 /**< PORT 3 */
    P4 = 4,                 /**< PORT 4 */
    P5 = 5,                 /**< PORT 5 */
    P6 = 6,                 /**< PORT 6 */
};

#ifndef DOXYGEN
#define HAVE_GPIO_STATE_T
typedef enum {
    GPIO_INPUT,
    GPIO_OUTPUT_PUSH_PULL,
    GPIO_OUTPUT_OPEN_DRAIN,     /**< not supported */
    GPIO_OUTPUT_OPEN_SOURCE,    /**< not supported */
    GPIO_USED_BY_PERIPHERAL,    /**< not supported */
    GPIO_DISCONNECT             = GPIO_INPUT,
} gpio_state_t;

#define HAVE_GPIO_SLEW_T
typedef enum {
    GPIO_SLEW_SLOWEST = 0,
    GPIO_SLEW_SLOW = 0,
    GPIO_SLEW_FAST = 0,
    GPIO_SLEW_FASTEST = 0,
} gpio_slew_t;

#define HAVE_GPIO_PULL_STRENGTH_T
typedef enum {
    GPIO_PULL_WEAKEST = 0,
    GPIO_PULL_WEAK = 0,
    GPIO_PULL_STRONG = 0,
    GPIO_PULL_STRONGEST = 0
} gpio_pull_strength_t;

#define HAVE_GPIO_DRIVE_STRENGTH_T
typedef enum {
    GPIO_DRIVE_WEAKEST = 0,
    GPIO_DRIVE_WEAK = 0,
    GPIO_DRIVE_STRONG = 0,
    GPIO_DRIVE_STRONGEST = 0
} gpio_drive_strength_t;
#endif /* !DOXYGEN */

/**
 * @brief   Enumeration of possible clock sources for a timer
 */
typedef enum {
    TIMER_CLOCK_SOURCE_TXCLK = TXSSEL_TXCLK,            /**< External TxCLK as clock source */
    TIMER_CLOCK_SOURCE_AUXILIARY_CLOCK = TXSSEL_ACLK,   /**< Auxiliary clock as clock source */
    TIMER_CLOCK_SOURCE_SUBMAIN_CLOCK = TXSSEL_SMCLK,    /**< Sub-system master clock as clock source */
    TIMER_CLOCK_SOURCE_INCLK = TXSSEL_INCLK,            /**< External INCLK as clock source */
} msp430_timer_clock_source_t;

/**
 * @brief   IDs of the different clock domains on the MSP430
 *
 * These can be used as internal clock sources for peripherals
 */
typedef enum {
    MSP430_CLOCK_SUBMAIN,                               /**< Subsystem main clock */
    MSP430_CLOCK_AUXILIARY,                             /**< Auxiliary clock */
    MSP430_CLOCK_NUMOF,                                 /**< Number of clock domains */
} msp430_clock_t;

/**
 * @brief   Timer configuration on an MSP430 timer
 */
typedef struct {
    msp430_timer_t *timer;                         /**< Hardware timer to use */
    /**
     * @brief   "Timer interrupt vector" register
     *
     * Use `&TIMER_A_IRQFLAGS` for `TIMER_A` or
     * `&TIMER_B_IRQFLAGS` for `TIMER_B`.
     */
    REG16 *irq_flags;
    msp430_timer_clock_source_t clock_source;   /**< Clock source to use */
} timer_conf_t;

/**
 * @name    MSP430 Common Peripheral Register Maps
 *
 * @details The addresses will be provided by the linker script using the
 *          vendor files.
 * @{
 */

/**
 * @brief   Register map of the timer A control registers
 */
extern msp430_timer_t TIMER_A;

/**
 * @brief   IRQ flags for TIMER_A
 *
 * Called TAIV in the data sheet / vendor files. This shallow alias
 * makes the name more readable and does impedance matching for the type
 * (`volatile uint16_t` vs `volatile short`).
 */
extern REG16 TIMER_A_IRQFLAGS;

/**
 * @brief   IRQ flags for TIMER_B
 *
 * Called TBIV in the data sheet / vendor files. This shallow alias
 * makes the name more readable and does impedance matching for the type
 * (`volatile uint16_t` vs `volatile short`).
 */
extern REG16 TIMER_B_IRQFLAGS;

/**
 * @brief   Register map of the timer B control registers
 */
extern msp430_timer_t TIMER_B;
/** @} */

/**
 * @brief   Initialize the basic clock system to provide the main clock,
 *          the subsystem clock, and the auxiliary clock.
 *
 * The main clock, the subsystem clock, and the auxiliary clock will be set up
 * as specified by `static const msp430_clock_params_t clock_params` in
 * the `periph_conf.h` of the board.
 *
 * @note    This function takes some time and typically is only called during
 *          boot.
 *
 * @post    The main clock, the subsystem clock and the auxiliary clock are
 *          are set up and stable
 */
void default_clock_init(void);

/**
 * @brief   Call during boot up process to initialize the clock
 *
 * @note    This is a weak alias for @ref default_clock_init so that this can
 *          be overwritten with a strong symbol from the board in case some
 *          special handling is required. The boards custom `clock_init()` can
 *          still call @ref default_clock_init if that is useful; or it could
 *          do everything from scratch.
 */
void clock_init(void);

/**
 * @brief   Get the configured submain clock frequency
 *
 * @note    This is only useful when implementing MSP430 peripheral drivers
 */
uint32_t PURE msp430_submain_clock_freq(void);

/**
 * @brief   Get the configured auxiliary clock frequency
 *
 * @note    This is only useful when implementing MSP430 peripheral drivers
 */
uint32_t PURE msp430_auxiliary_clock_freq(void);

/**
 * @brief   Increase the refcount of the given clock
 *
 * @param[in]   clock       clock domain to acquire
 *
 * @warning This is an internal function and must only be called from
 *          peripheral drivers
 * @note    An assertion will blow when the count exceeds capacity
 */
void msp430_clock_acquire(msp430_clock_t clock);

/**
 * @brief   Decrease the refcount of the subsystem main clock
 *
 * @param[in]   clock       clock domain to acquire
 *
 * @warning This is an internal function and must only be called from
 *          peripheral drivers
 * @note    An assertion will blow when the count drops below zero
 */
void msp430_clock_release(msp430_clock_t clock);

#ifdef __cplusplus
}
#endif

/** @} */
