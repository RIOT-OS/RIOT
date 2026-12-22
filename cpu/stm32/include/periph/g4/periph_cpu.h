/*
 * SPDX-FileCopyrightText: 2020 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_stm32
 * @{
 *
 * @file
 * @brief           STM3G4 CPU specific definitions for internal peripheral handling
 *
 * @author          Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Available number of ADC devices
 *
 * Only ADC1 and ADC2 are supported, ADC3 to ADC5 of the STM32G47x/G48x/G49x
 * are not yet supported by the driver.
 */
#if defined(ADC2)
#  define ADC_DEVS          (2U)
#else
#  define ADC_DEVS          (1U)
#endif

/**
 * @brief   ADC voltage regulator start-up time [us]
 */
#define ADC_T_ADCVREG_STUP_US   (20)

/**
 * @brief   Maximum ADC clock frequency [Hz]
 */
#define ADC_CLK_MAX             (60000000UL)

/**
 * @brief   ADC sampling time of regular channels (47.5 ADC clock cycles)
 *
 * The driver uses this sampling time for all channels except V_BAT and
 * V_REFINT. It is longer than required at the maximum ADC clock and gives
 * sources with higher impedance enough time to charge the sampling capacitor.
 */
#ifndef ADC_SMP_MIN_VAL
#  define ADC_SMP_MIN_VAL       (0x4)
#endif

/**
 * @brief   ADC sampling time for V_BAT and V_REFINT (640.5 ADC clock cycles)
 *
 * V_BAT and V_REFINT require a sampling time of at least 12 us and 4 us.
 */
#ifndef ADC_SMP_VBAT_VAL
#  define ADC_SMP_VBAT_VAL      (0x7)
#endif

/**
 * @name    Real time counter configuration
 * @{
 */
#define RTT_MAX_VALUE  (0x0000ffff) /* 16-bit LPTIM */
/* determined with tests/periph/rtt_min */
#define RTT_MIN_OFFSET (4U)
/** @} */

#ifndef DOXYGEN
/**
 * @brief   Override ADC resolution values
 * @{
 */
#  define HAVE_ADC_RES_T
typedef enum {
    ADC_RES_6BIT  = (ADC_CFGR_RES),     /**< ADC resolution: 6 bit */
    ADC_RES_8BIT  = (ADC_CFGR_RES_1),   /**< ADC resolution: 8 bit */
    ADC_RES_10BIT = (ADC_CFGR_RES_0),   /**< ADC resolution: 10 bit */
    ADC_RES_12BIT = (0x00),             /**< ADC resolution: 12 bit */
    ADC_RES_14BIT = (0xfe), /**< ADC resolution: 14 bit (not supported) */
    ADC_RES_16BIT = (0xff)  /**< ADC resolution: 16 bit (not supported) */
} adc_res_t;
/** @} */

/**
 * @brief   Starting address of the ROM bootloader
 *          see application note AN2606
 */
#  define STM32_BOOTLOADER_ADDR (0x1FFF0000)

/**
 * @name   Constants for internal VBAT ADC line
 * @{
 */
#  define VBAT_ADC_RES      ADC_RES_12BIT
#  define VBAT_ADC_MAX      4095
/** @} */

#endif /* ndef DOXYGEN */

#ifdef __cplusplus
}
#endif

/** @} */
