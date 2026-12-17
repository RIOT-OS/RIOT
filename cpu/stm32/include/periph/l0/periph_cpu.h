/*
 * SPDX-FileCopyrightText: 2015-2017 Freie Universität Berlin
 * SPDX-FileCopyrightText: 2017 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_stm32
 * @{
 *
 * @file
 * @brief           STM32L0 CPU specific definitions for internal peripheral handling
 *
 * @author          Hauke Petersen <hauke.petersen@fu-berlin.de>
 * @author          Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 */

#ifdef __cplusplus
extern "C" {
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
#  define STM32_BOOTLOADER_ADDR (0x1FF00000)

/**
 * @brief   Override ADC resolution values
 * @{
 */
#  define HAVE_ADC_RES_T
typedef enum {
    ADC_RES_6BIT  = (ADC_CFGR1_RES),    /**< ADC resolution: 6 bit */
    ADC_RES_8BIT  = (ADC_CFGR1_RES_1),  /**< ADC resolution: 8 bit */
    ADC_RES_10BIT = (ADC_CFGR1_RES_0),  /**< ADC resolution: 10 bit */
    ADC_RES_12BIT = (0x00),             /**< ADC resolution: 12 bit */
    ADC_RES_14BIT = (0xfe),     /**< ADC resolution: 14 bit (not supported)*/
    ADC_RES_16BIT = (0xff)      /**< ADC resolution: 16 bit (not supported)*/
} adc_res_t;
/** @} */
#endif /* ndef DOXYGEN */

/**
 * @name    EEPROM configuration
 * https://www.st.com/en/microcontrollers-microprocessors/stm32l0-series.html#products
 * @{
 */
#define EEPROM_START_ADDR          (0x08080000)
#if defined(CPU_LINE_STM32L072xx) || defined(CPU_LINE_STM32L073xx)
#  define EEPROM_SIZE              (6144U)  /* 6kB */
#elif defined(CPU_LINE_STM32L052xx) || defined(CPU_LINE_STM32L053xx)
#  define EEPROM_SIZE              (2048U)  /* 2kB */
#elif defined(CPU_LINE_STM32L031xx)
#  define EEPROM_SIZE              (1024U)  /* 1kB */
#elif defined(CPU_LINE_STM32L010xB) || defined(CPU_LINE_STM32L011x3) || \
      defined(CPU_LINE_STM32L011x4) || defined(CPU_LINE_STM32L021x4) || \
      defined(CPU_MODEL_STM32L011K4)
#  define EEPROM_SIZE              (512U)   /* 512B */
#elif defined(CPU_LINE_STM32L010x6) || defined(CPU_LINE_STM32L010x8)
#  define EEPROM_SIZE              (256U)   /* 256B */
#elif defined(CPU_LINE_STM32L010x4)
#  define EEPROM_SIZE              (128U)   /* 128B */
#endif
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
