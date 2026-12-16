/*
 * SPDX-FileCopyrightText: 2017 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_stm32
 * @{
 *
 * @file
 * @brief           STM32L4 CPU specific definitions for internal peripheral handling
 *
 * @author          Hauke Petersen <hauke.petersen@fu-berlin.de>
 *
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Available number of ADC devices
 */
#if defined(ADC3)
#  define ADC_DEVS          (3U)
#elif defined(ADC2)
#  define ADC_DEVS          (2U)
#elif defined(ADC1)
#  define ADC_DEVS          (1U)
#else
#  error "Can't determine the number of ADC devices"
#endif

#if defined(CPU_MODEL_STM32L412KB) || defined(CPU_MODEL_STM32L432KC) || \
    defined(CPU_MODEL_STM32L452CE) || defined(CPU_MODEL_STM32L452RE) || \
    defined(CPU_MODEL_STM32L475VG) || defined(CPU_MODEL_STM32L476RG) || \
    defined(CPU_MODEL_STM32L476VG) || defined(CPU_MODEL_STM32L496AG) || \
    defined(CPU_MODEL_STM32L496ZG) || defined(CPU_MODEL_STM32L4R5ZI)
/**
 * @brief   ADC voltage regulator start-up time [us]
 */
#  define ADC_T_ADCVREG_STUP_US (20)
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
 * @brief   Starting address of the ROM bootloader
 *          see application note AN2606
 */
#  define STM32_BOOTLOADER_ADDR (0x1FFF0000)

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
