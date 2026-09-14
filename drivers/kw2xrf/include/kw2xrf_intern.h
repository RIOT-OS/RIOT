/*
 * SPDX-FileCopyrightText: 2016 Phytec Messtechnik GmbH
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     drivers_kw2xrf
 * @{
 *
 * @file
 * @brief       Internal function interfaces for kw2xrf driver
 *
 * @author      Johann Fischer <j.fischer@phytec.de>
 */

#include <stdint.h>
#include "kw2xrf.h"
#include "macros/math.h"
#include "time_units.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Power Modes
 */
typedef enum {
    KW2XRF_HIBERNATE = 0,
    KW2XRF_DOZE,
    KW2XRF_IDLE,
    KW2XRF_AUTODOZE,
} kw2xrf_powermode_t;

/**
 * @brief   Set a certain bit of a kw2xrf register
 *
 * @param[in] dev       kw2xrf device descriptor
 * @param[in] reg       address of register
 * @param[in] bit       set this bit
 */
static inline void kw2xrf_set_dreg_bit(kw2xrf_t *dev, uint8_t reg, uint8_t bit)
{
    uint8_t tmp = kw2xrf_read_dreg(dev, reg);
    tmp |= bit;
    kw2xrf_write_dreg(dev, reg, tmp);
}

/**
 * @brief   Clear a certain bit of a kw2xrf register
 *
 * @param[in] dev       kw2xrf device descriptor
 * @param[in] reg       address of register
 * @param[in] bit       set this bit
 */
static inline void kw2xrf_clear_dreg_bit(kw2xrf_t *dev, uint8_t reg, uint8_t bit)
{
    uint8_t tmp = kw2xrf_read_dreg(dev, reg);
    tmp &= ~bit;
    kw2xrf_write_dreg(dev, reg, tmp);
}

/**
 * @brief   Enable any transceiver interrupt to assert IRQ_B
 *
 * @param[in] dev       kw2xrf device descriptor
 */
static inline void kw2xrf_enable_irq_b(kw2xrf_t *dev)
{
    kw2xrf_clear_dreg_bit(dev, MKW2XDM_PHY_CTRL4, MKW2XDM_PHY_CTRL4_TRCV_MSK);
}

/**
 * @brief   Mask all transceiver interrupts to assert IRQ_B
 *
 * @param[in] dev       kw2xrf device descriptor
 */
static inline void kw2xrf_mask_irq_b(kw2xrf_t *dev)
{
    kw2xrf_set_dreg_bit(dev, MKW2XDM_PHY_CTRL4, MKW2XDM_PHY_CTRL4_TRCV_MSK);
}

/**
 * @brief   Disable all interrupts on transceiver
 *
 * @param[in] dev       kw2xrf device descriptor
 */
void kw2xrf_disable_interrupts(kw2xrf_t *dev);

/**
 * @brief   Write the vendor recommended register overwrites
 *
 * @param[in] dev       kw2xrf device descriptor
 */
void kw2xrf_update_overwrites(kw2xrf_t *dev);

/**
 * @brief   Check the CLK_OUT setting of the transceiver
 *
 * @param[in] dev       kw2xrf device descriptor
 */
void kw2xrf_set_out_clk(kw2xrf_t *dev);

/**
 * @brief   Set power mode for device
 *
 * @param[in] dev       kw2xrf device descriptor
 * @param[in] pm        power mode value
 */
void kw2xrf_set_power_mode(kw2xrf_t *dev, kw2xrf_powermode_t pm);

/**
 * @brief   Check if the transceiver can be switched to idle
 *
 * @param[in] dev       kw2xrf device descriptor
 *
 * @retval  1   no TX sequence is running
 * @retval  0   otherwise

 */
int kw2xrf_can_switch_to_idle(kw2xrf_t *dev);

/**
 * @brief   Timebase values
 */
typedef enum kw2xrf_timer_timebase {
    KW2XRF_TIMEBASE_500000HZ = 2,
    KW2XRF_TIMEBASE_250000HZ,
    KW2XRF_TIMEBASE_125000HZ,
    KW2XRF_TIMEBASE_62500HZ,
    KW2XRF_TIMEBASE_31250HZ,
    KW2XRF_TIMEBASE_15625HZ,
} kw2xrf_timer_timebase_t;

/**
 * @brief Event Timer time base
 *
 * Determines both the resolution of RX timestamps and the granularity of the
 * sequence timeouts.
 * 500 kHz ->  2 us,  33.554 s
 * 250 kHz ->  4 us,  67.109 s
 * 125 kHz ->  8 us, 134.218 s
 * 62.5 kHz -> 16 us (one symbol), 268.436 s
 * 31.25 kHz -> 32 us, 536.871 s
 * 15.625 kHz -> 64 us, 1073.742 s
 */
#ifndef CONFIG_KW2XRF_TIMEBASE
#  define CONFIG_KW2XRF_TIMEBASE  KW2XRF_TIMEBASE_62500HZ
#endif

/**
 * @brief Event Timer frequency in Hz
 */
#define KW2XRF_TIMER_FREQ   (2000000UL >> CONFIG_KW2XRF_TIMEBASE)

/**
 * @brief Nanoseconds per Event Timer tick
 */
#define KW2XRF_TICK_NS      (NS_PER_SEC / KW2XRF_TIMER_FREQ)

/**
 * @brief Convert a duration in symbol to Event Timer ticks
 */
#define KW2XRF_SYMS_TO_TICKS(syms) \
    ((uint32_t)DIV_ROUND_UP((uint64_t)(syms) * KW2XRF_TIMER_FREQ, (uint64_t)IEEE802154_SYMBOL_RATE_HZ))

/**
 * @brief   Initialize the Event Timer Block (up counter)
 *
 * The Event Timer Block provides:
 *   - Abort an RX and CCA sequence at pre-determined time
 *   - Latches "timestamp" value during packet reception
 *   - Initiates timer-triggered sequences
 *
 * @param[in] dev       kw2xrf device descriptor
 * @param[in] tb        timer base value
 */
void kw2xrf_timer_init(kw2xrf_t *dev, kw2xrf_timer_timebase_t tb);

/**
 * @brief   Enable start sequence time
 *
 * @param[in] dev       kw2xrf device descriptor
 */
void kw2xrf_timer2_seq_start_on(kw2xrf_t *dev);

/**
 * @brief   Disable start sequence timer
 *
 * @param[in] dev       kw2xrf device descriptor
 */
void kw2xrf_timer2_seq_start_off(kw2xrf_t *dev);

/**
 * @brief   Enable abort sequence timer
 *
 * @param[in] dev       kw2xrf device descriptor
 */
void kw2xrf_timer3_seq_abort_on(kw2xrf_t *dev);

/**
 * @brief   Disable abort sequence timer
 *
 * @param[in] dev       kw2xrf device descriptor
 */
void kw2xrf_timer3_seq_abort_off(kw2xrf_t *dev);

/**
 * @brief   Use T2CMP or T2PRIMECMP to Trigger Transceiver Operations
 *
 * @param[in] dev       kw2xrf device descriptor
 * @param[in] timeout   timeout value
 */
void kw2xrf_trigger_tx_ops_enable(kw2xrf_t *dev, uint32_t timeout);

/**
 * @brief   Disable Trigger for Transceiver Operations
 *
 * @param[in] dev       kw2xrf device descriptor
 */
void kw2xrf_trigger_tx_ops_disable(kw2xrf_t *dev);

/**
 * @brief   Use T3CMP to Abort an RX operation
 *
 * @param[in] dev       kw2xrf device descriptor
 * @param[in] timeout   timeout value
 */
void kw2xrf_abort_rx_ops_enable(kw2xrf_t *dev, uint32_t timeout);

/**
 * @brief   Disable Trigger to Abort an RX operation
 *
 * @param[in] dev       kw2xrf device descriptor
 */
void kw2xrf_abort_rx_ops_disable(kw2xrf_t *dev);

/**
 * @brief   Enable sequence timeout
 *
 * @param[in] dev       kw2xrf device descriptor
 * @param[in] timeout   timeout value
 */
void kw2xrf_seq_timeout_on(kw2xrf_t *dev, uint32_t timeout);

/**
 * @brief   Disable sequence timeout
 *
 * @param[in] dev       kw2xrf device descriptor
 */
void kw2xrf_seq_timeout_off(kw2xrf_t *dev);

/**
 * @brief   Returns Timestamp of the actual received packet
 *
 * @param[in] dev       kw2xrf device descriptor
 *
 * @return              timestamp value
 */
uint32_t kw2xrf_get_timestamp(kw2xrf_t *dev);

#ifdef __cplusplus
}
#endif

/** @} */
