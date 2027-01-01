/*
 * SPDX-FileCopyrightText: 2020 Locha Inc
 * SPDX-FileCopyrightText: 2026 luisan00
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_cc26x2_cc13x2_rf
 * @{
 *
 * @file
 * @brief           Internals of the CC13x2 sub-GHz IEEE 802.15.4g radio driver:
 *                  frequency bands, channel plans and the functions the
 *                  radio HAL operations are built on
 *
 * @author          Jean Pierre Dudey <jeandudey@hotmail.com>
 * @author          Luis A. Ruiz <luisan00@hotmail.com>
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#include "cpu.h"
#include "iolist.h"
#include "macros/units.h"
#include "net/ieee802154.h"

#include "cc26xx_cc13xx_rfc_common_cmd.h"
#include "cc26xx_cc13xx_rfc_prop_cmd.h"

#include "cc26xx_cc13xx_rfc_mailbox.h"
#include "cc26xx_cc13xx_rfc_prop_mailbox.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Number of receive buffers, at least 2
 *
 * Each one holds the longest MR-FSK frame. One stays free for the RF Core, so
 * up to this number minus one received frames can wait to be read.
 */
#ifndef CONFIG_CC26X2_CC13X2_RF_RX_BUF_NUMOF
#  define CONFIG_CC26X2_CC13X2_RF_RX_BUF_NUMOF (4)
#endif

static_assert(CONFIG_CC26X2_CC13X2_RF_RX_BUF_NUMOF >= 2,
              "CONFIG_CC26X2_CC13X2_RF_RX_BUF_NUMOF must be 2 at least");

/**
 * @name    SUN PHY frequency band
 *
 * The driver implements the 2-FSK modes of the MR-FSK PHY listed in
 * cc26x2_cc13x2_rf_set_fsk_mode(), with the radio settings that TI gives for
 * the 770 to 930 MHz RF front end of the CC1312R1, CC1352R1 and CC1352P1
 * LaunchPads. These bands have channel plans for those modes inside that
 * range. Each plan is given as the frequency of channel 0 and the channel
 * numbers of the band, for a channel spacing (IEEE Std 802.15.4-2024, Table
 * 11-14):
 *
 * | Band  | 100 kHz          | 200 kHz                 | 400 kHz                | 600 kHz         |
 * |:----- |:---------------- |:----------------------- |:---------------------- |:--------------- |
 * | 780   |                  | 779.2 MHz, 0-38         | 779.4 MHz, 0-18        |                 |
 * | 863   | 863.1 MHz, 0-68  | 863.1 MHz, 0-34         |                        |                 |
 * | 866   | 865.1 MHz, 0-28  | 865.1 MHz, 0-14         |                        |                 |
 * | 867   | 863.1 MHz, 30-58 | 863.1 MHz, 15-29        | 863.2 MHz, 8-14        |                 |
 * | 870   | 870.1 MHz, 0-58  | 870.2 MHz, 0-28         |                        |                 |
 * | 915   |                  | 902.2 MHz, 0-128        | 902.4 MHz, 0-63        |                 |
 * | 915-a |                  | 902.2 MHz, 0-128        | 902.4 MHz, 0-63        |                 |
 * | 915-b |                  | 902.2 MHz, 0-26, 65-128 | 902.4 MHz, 0-12, 32-63 |                 |
 * | 915-c |                  | 902.2 MHz, 65-128       | 902.4 MHz, 32-63       |                 |
 * | 915-d |                  | 902.2 MHz, 65-93        | 902.4 MHz, 32-46       |                 |
 * | 915-e |                  | 902.2 MHz, 65-78        | 902.4 MHz, 32-38       |                 |
 * | 917   |                  | 917.1 MHz, 0-31         | 917.3 MHz, 0-15        |                 |
 * | 919   |                  | 902.2 MHz, 85-103       | 902.4 MHz, 42-51       |                 |
 * | 920   |                  | 920.6 MHz, 0-37         | 920.9 MHz, 0-17        | 920.8 MHz, 0-11 |
 * | 920-a |                  | 902.2 MHz, 92-111       |                        |                 |
 * | 920-b |                  | 902.2 MHz, 90-113       | 902.4 MHz, 45-56       |                 |
 *
 * The 867 MHz band uses the channel numbers of the 863 MHz band, and the
 * 915 MHz-a to 915 MHz-e, 919 MHz, 920 MHz-a and 920 MHz-b bands those of the
 * 915 MHz band. Except for 915 MHz-a and 915 MHz-b, their first channel is
 * not channel 0. The channel spacing is selected with
 * #CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ.
 *
 * For the 863 MHz band there is also the plan of IEEE Std 802.15.4g-2012, for
 * compatibility with other radios: #CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT.
 *
 * The other bands are not available. The 169 MHz, 450 MHz, 470 MHz and
 * 1427 MHz bands are outside the 770 to 930 MHz of the RF front end of the
 * LaunchPads, the modes of the 896 MHz, 901 MHz and 928 MHz bands are not
 * implemented, and the 2450 MHz band is not supported yet.
 *
 * Pick the band that is allowed where the device is used: the driver does not
 * check any regulation, neither the band nor duty cycle or channel limits.
 *
 * Select the band by setting one of these macros to 1, for example
 * `CFLAGS += -DCONFIG_CC26X2_CC13X2_RF_BAND_915=1`. With Kconfig it is
 * chosen in "Sub-GHz frequency band", in the "CC13x2 sub-GHz radio" menu of
 * the CPU. Without any, the band is #CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT,
 * and with more than one the build fails.
 * @{
 */
#if defined(DOXYGEN)
#  define CONFIG_CC26X2_CC13X2_RF_BAND_780             /**< 780 MHz band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_863             /**< 863 MHz band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_866             /**< 866 MHz band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_867             /**< 867 MHz band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_870             /**< 870 MHz band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_915             /**< 915 MHz band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_915_A           /**< 915 MHz-a band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_915_B           /**< 915 MHz-b band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_915_C           /**< 915 MHz-c band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_915_D           /**< 915 MHz-d band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_915_E           /**< 915 MHz-e band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_917             /**< 917 MHz band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_919             /**< 919 MHz band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_920             /**< 920 MHz band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_920_A           /**< 920 MHz-a band */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_920_B           /**< 920 MHz-b band */
/**
 * @brief   The 863 MHz band with the channel plan of TI's 15.4-Stack and of
 *          RIOT's AT86RF215 driver, the default
 *
 * The plan is there for compatibility with those radios. It is the one that
 * IEEE Std 802.15.4g-2012, Table 68d, has for the MR-FSK PHY in the 863 MHz
 * band. IEEE Std 802.15.4-2024, Table 11-14, has another one:
 *
 * | Channel spacing | IEEE Std 802.15.4-2024 | This plan         |
 * |:--------------- |:---------------------- |:----------------- |
 * | 100 kHz         | 863.1 MHz, 0-68        | not available     |
 * | 200 kHz         | 863.1 MHz, 0-34        | 863.125 MHz, 0-33 |
 * | 400 kHz         | not available          | 863.225 MHz, 0-16 |
 *
 * The channels of the two plans are 25 kHz apart. The plan comes from
 * `ti154stack_rf_config_common.js` of the SimpleLink SDK and from
 * `drivers/at86rf215/at86rf215_fsk.c`.
 *
 * It is the default so that a node with the default configuration is on
 * the frequency of a node with RIOT's AT86RF215 driver: with the default
 * channel spacing of this plan (400 kHz), symbol rate (200 ksym/s),
 * modulation index (1.0) and channel (5) of the stack, it is on
 * 865.225 MHz like that driver in its default MR-FSK configuration. The
 * AT86RF215 has to be set to the MR-FSK PHY and to 2-FSK for it, as its own
 * defaults are O-QPSK and 4-FSK. For the plan of IEEE Std 802.15.4-2024
 * select #CONFIG_CC26X2_CC13X2_RF_BAND_863.
 */
#  define CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT
#else
/* how many bands are selected, the compatibility plan counts as one */
#  define CC26X2_CC13X2_RF_BANDS_SELECTED \
    (IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_780) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_863) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_866) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_867) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_870) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915_A) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915_B) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915_C) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915_D) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915_E) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_917) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_919) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_920) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_920_A) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_920_B) + \
     IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT))
#  if CC26X2_CC13X2_RF_BANDS_SELECTED == 0
/* the default: the 863 MHz band with the compatibility plan */
#    undef CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT
#    define CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT 1
#  elif CC26X2_CC13X2_RF_BANDS_SELECTED > 1
#    error "more than one CONFIG_CC26X2_CC13X2_RF_BAND_* selected"
#  endif
#endif
/** @} */

/**
 * @brief   Channel spacing in kHz: 100, 200, 400 or 600
 *
 * The standard ties the spacing to the operating mode of each band (IEEE Std
 * 802.15.4-2024, Table 11-14 with Tables 20-7, 20-8 and 20-10). The radio
 * HAL has no field for it, so the spacing is chosen at build time,
 * independent of the mode set with config_phy: pick the one of the mode that
 * is going to be used. These are the modes of the standard that the driver
 * implements, as symbol rate in ksym/s and modulation index:
 *
 * | Band                       | 100 kHz | 200 kHz                  | 400 kHz                   |
 * |:-------------------------- |:------- |:------------------------ |:------------------------- |
 * | 780                        |         | 50/1.0                   | 100/1.0                   |
 * | 863, 866, 870              | 50/0.5  | 100/0.5, 150/0.5         |                           |
 * | 867                        | 50/0.5  | 100/0.5, 150/0.5         | 200/0.5, 300/0.5          |
 * | 915, 917                   |         | 50/1.0                   | 150/0.5, 200/0.5          |
 * | 915-a to 915-e, 919, 920-b |         | 50/1.0, 100/0.5, 150/0.5 | 200/0.5, 300/0.5          |
 * | 920                        |         | 50/1.0                   | 100/1.0, 150/0.5, 300/0.5 |
 * | 920-a                      |         | 50/1.0, 100/0.5, 150/0.5 |                           |
 *
 * The 920 band also has a 600 kHz spacing, with 200/1.0 and 300/0.5.
 *
 * The build fails if the driver has no plan for the band and the spacing.
 *
 * The default is 200 kHz, except for the compatibility plan
 * #CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT, where it is 400 kHz like in RIOT's
 * AT86RF215 driver. With Kconfig it is chosen in "Sub-GHz channel spacing",
 * in the same menu.
 */
#ifndef CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ
#  if IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT)
#    define CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ (400U)
#  else
#    define CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ (200U)
#  endif
#endif

/**
 * @brief   Use the 20 dBm PA of the CC1352P for the TX powers above the
 *          table of the standard PA
 *
 * Only has effect on a board whose 20 dBm PA is matched for the sub-GHz band,
 * like the LAUNCHXL-CC1352P1 (BOARD_CC1352P_LAUNCHPAD_PA20_SUBGHZ). A TX
 * power above the highest entry of the standard PA table then selects the
 * 20 dBm PA, up to 20 dBm.
 *
 * It is off by default: the driver does not check any regulation.
 */
#ifdef DOXYGEN
#  define CONFIG_CC26X2_CC13X2_RF_PA20
#endif

/**
 * @name    SUN PHY channel information
 *
 * The frequency of channel `n` is `CHAN_CENTER_FREQ0 + n * CHAN_SPACING`
 * (IEEE Std 802.15.4-2024, 11.1.3.9), and the channels of the band are
 * `CHAN_MIN` to `CHAN_MAX`, see cc26x2_cc13x2_rf_chan_is_valid(). The values
 * are those of Table 11-14 of the standard, except with
 * #CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT.
 *
 * `CC26X2_CC13X2_RF_CENTER_FREQ` is the center frequency of the band in MHz,
 * for the `centerFreq` field of CMD_PROP_RADIO_DIV_SETUP. In the 863 MHz band
 * it is 868, the value of TI's settings for 868 MHz.
 *
 * `CC26X2_CC13X2_RF_LO_DIVIDER` is the `loDivider` field of that command. TI
 * derives it from the frequency: 5 from 863 MHz up and 6 from 719 MHz up
 * (`getLoDivider()` in `radioconfig/.meta/parameter_handler.js` of the SDK).
 * @{
 */
/** @brief   Channel spacing in Hz */
#define CC26X2_CC13X2_RF_CHAN_SPACING           KHZ(CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ)

#if IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_780) || defined(DOXYGEN)
/** @brief   Center frequency of the band in MHz */
#  define CC26X2_CC13X2_RF_CENTER_FREQ          (783U)
/** @brief   LO divider of the band */
#  define CC26X2_CC13X2_RF_LO_DIVIDER           (6U)
#  if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
/** @brief   Center frequency of channel 0 in Hz */
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(779200)
/** @brief   Lowest channel number of the band */
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
/** @brief   Highest channel number of the band */
#    define CC26X2_CC13X2_RF_CHAN_MAX           (38)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(779400)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (18)
#  endif
#elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_863)
#  define CC26X2_CC13X2_RF_CENTER_FREQ          (868U)
#  if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 100
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(863100)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (68)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(863100)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (34)
#  endif
#elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT)
/* the plan of 802.15.4g-2012, see CONFIG_CC26X2_CC13X2_RF_BAND_863_COMPAT */
#  define CC26X2_CC13X2_RF_CENTER_FREQ          (868U)
#  if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(863125)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (33)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(863225)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (16)
#  endif
#elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_866)
#  define CC26X2_CC13X2_RF_CENTER_FREQ          (867U)
#  if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 100
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(865100)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (28)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(865100)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (14)
#  endif
#elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_867)
#  define CC26X2_CC13X2_RF_CENTER_FREQ          (868U)
#  if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 100
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(863100)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (30)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (58)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(863100)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (15)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (29)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(863200)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (8)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (14)
#  endif
#elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_870)
#  define CC26X2_CC13X2_RF_CENTER_FREQ          (873U)
#  if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 100
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(870100)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (58)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(870200)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (28)
#  endif
#elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_917)
#  define CC26X2_CC13X2_RF_CENTER_FREQ          (920U)
#  if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(917100)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (31)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(917300)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (15)
#  endif
#elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_920)
#  define CC26X2_CC13X2_RF_CENTER_FREQ          (924U)
#  if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(920600)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (37)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(920900)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (17)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 600
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(920800)
#    define CC26X2_CC13X2_RF_CHAN_MIN           (0)
#    define CC26X2_CC13X2_RF_CHAN_MAX           (11)
#  endif
#else
/* The remaining bands use the channel numbers of the 915 MHz band */
#  if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(902200)
#  elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#    define CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0  KHZ(902400)
#  endif
#  if (IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915)) || \
      (IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915_A))
#    define CC26X2_CC13X2_RF_CENTER_FREQ        (915U)
#    if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#      define CC26X2_CC13X2_RF_CHAN_MIN         (0)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (128)
#    elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#      define CC26X2_CC13X2_RF_CHAN_MIN         (0)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (63)
#    endif
#  elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915_B)
#    define CC26X2_CC13X2_RF_CENTER_FREQ        (915U)
#    if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#      define CC26X2_CC13X2_RF_CHAN_MIN         (0)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (128)
/** @brief   First channel of the part of the range that is not in the band */
#      define CC26X2_CC13X2_RF_CHAN_GAP_MIN     (27)
/** @brief   Last channel of the part of the range that is not in the band */
#      define CC26X2_CC13X2_RF_CHAN_GAP_MAX     (64)
#    elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#      define CC26X2_CC13X2_RF_CHAN_MIN         (0)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (63)
#      define CC26X2_CC13X2_RF_CHAN_GAP_MIN     (13)
#      define CC26X2_CC13X2_RF_CHAN_GAP_MAX     (31)
#    endif
#  elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915_C)
#    define CC26X2_CC13X2_RF_CENTER_FREQ        (922U)
#    if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#      define CC26X2_CC13X2_RF_CHAN_MIN         (65)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (128)
#    elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#      define CC26X2_CC13X2_RF_CHAN_MIN         (32)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (63)
#    endif
#  elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915_D)
#    define CC26X2_CC13X2_RF_CENTER_FREQ        (918U)
#    if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#      define CC26X2_CC13X2_RF_CHAN_MIN         (65)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (93)
#    elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#      define CC26X2_CC13X2_RF_CHAN_MIN         (32)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (46)
#    endif
#  elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_915_E)
#    define CC26X2_CC13X2_RF_CENTER_FREQ        (917U)
#    if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#      define CC26X2_CC13X2_RF_CHAN_MIN         (65)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (78)
#    elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#      define CC26X2_CC13X2_RF_CHAN_MIN         (32)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (38)
#    endif
#  elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_919)
#    define CC26X2_CC13X2_RF_CENTER_FREQ        (921U)
#    if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#      define CC26X2_CC13X2_RF_CHAN_MIN         (85)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (103)
#    elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#      define CC26X2_CC13X2_RF_CHAN_MIN         (42)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (51)
#    endif
#  elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_920_A)
#    define CC26X2_CC13X2_RF_CENTER_FREQ        (923U)
#    if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#      define CC26X2_CC13X2_RF_CHAN_MIN         (92)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (111)
#    endif
#  elif IS_ACTIVE(CONFIG_CC26X2_CC13X2_RF_BAND_920_B)
#    define CC26X2_CC13X2_RF_CENTER_FREQ        (923U)
#    if CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 200
#      define CC26X2_CC13X2_RF_CHAN_MIN         (90)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (113)
#    elif CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ == 400
#      define CC26X2_CC13X2_RF_CHAN_MIN         (45)
#      define CC26X2_CC13X2_RF_CHAN_MAX         (56)
#    endif
#  else
#    error "no CONFIG_CC26X2_CC13X2_RF_BAND_* selected"
#  endif
#endif

#ifndef CC26X2_CC13X2_RF_CHAN_MAX
#  error "CONFIG_CC26X2_CC13X2_RF_CHAN_SPACING_KHZ: the driver has no such plan"
#endif

#ifndef CC26X2_CC13X2_RF_LO_DIVIDER
/* every band from 863 MHz up */
#  define CC26X2_CC13X2_RF_LO_DIVIDER           (5U)
#endif
/** @} */

/**
 * @brief   Length of the status the RF Core appends to a received frame
 *
 * The RF Core can append a few fields after the PSDU, such as the RSSI, a
 * time stamp or a status byte. The driver asks for the RSSI, one byte, from
 * which the LQI is derived, and for the RAT time stamp, four bytes, from which
 * the ACK of the frame is timed.
 *
 * @note    This has to match what @ref cc26x2_cc13x2_rf_cmd_prop_rx_adv asks the RF Core
 *          to append.
 */
#define CC26X2_CC13X2_RF_RX_STATUS_LEN (5U)

/**
 * @name    Fields of the PHR of an MR-FSK frame
 *
 * IEEE Std 802.15.4-2024, 20.2.3. The RF Core keeps the PHR as a 16-bit
 * little-endian value whose bit 15 is the first over the air
 * (SWCU185G, 25.10.5.2.1 and 25.10.5.4.2).
 * @{
 */
#define CC26X2_CC13X2_RF_PHR_MODE_SWITCH    (0x8000U) /**< Mode Switch */
#define CC26X2_CC13X2_RF_PHR_FCS_TYPE       (0x1000U) /**< FCS Type: 2-byte FCS if set */
#define CC26X2_CC13X2_RF_PHR_DATA_WHITENING (0x0800U) /**< Data Whitening */
#define CC26X2_CC13X2_RF_PHR_FRAME_LEN_MASK (0x07FFU) /**< Frame Length: PSDU with FCS */
/** @} */

/**
 * @brief   Duration of a CCA in microseconds
 *
 * IEEE Std 802.15.4-2024, 11.2.8: the CCA detection time is phyCcaDuration,
 * which is 8 symbol periods when the PHY does not recommend another value
 * (Table 12-2). The symbol period of the SUN FSK PHY for MAC and PHY timing
 * is 20 us in the bands of this driver (Table 20-1).
 *
 * ieee802154_get_cca_time() from https://github.com/RIOT-OS/RIOT/pull/22737
 * gives the same 160 us: switch to it once that PR is merged.
 */
#define CC26X2_CC13X2_RF_CCA_DURATION_US    (160U)

/**
 * @brief   Backoff period of CSMA-CA, in microseconds
 *
 * IEEE Std 802.15.4-2024, 6.3.2.1 and Table 8-36: macUnitBackoffPeriod is
 * aTurnaroundTime plus phyCcaDuration, 1 ms and 160 us for the SUN FSK PHY in
 * the bands of this driver. It is the period the SubMAC uses when it does the
 * backoffs.
 */
#define CC26X2_CC13X2_RF_BACKOFF_PERIOD_US  (IEEE802154G_ATURNAROUNDTIME_US + \
                                             CC26X2_CC13X2_RF_CCA_DURATION_US)

/**
 * @brief   Check that a channel number is one of the selected band
 *
 * @param[in]   chan    channel number
 *
 * @retval  true if the channel belongs to the band
 * @retval  false otherwise
 */
static inline bool cc26x2_cc13x2_rf_chan_is_valid(uint16_t chan)
{
    /* signed, as the lowest channel is 0 in most bands */
    const int num = chan;

    if ((num < CC26X2_CC13X2_RF_CHAN_MIN) || (num > CC26X2_CC13X2_RF_CHAN_MAX)) {
        return false;
    }
#ifdef CC26X2_CC13X2_RF_CHAN_GAP_MIN
    if ((num >= CC26X2_CC13X2_RF_CHAN_GAP_MIN) &&
        (num <= CC26X2_CC13X2_RF_CHAN_GAP_MAX)) {
        return false;
    }
#endif
    return true;
}

/**
 * @brief   Get the center frequency of a channel
 *
 * @param[in]   chan    channel number
 *
 * @return  the frequency in Hz
 */
static inline uint32_t cc26x2_cc13x2_rf_chan_freq(uint16_t chan)
{
    return (uint32_t)CC26X2_CC13X2_RF_CHAN_CENTER_FREQ0 +
           (uint32_t)chan * (uint32_t)CC26X2_CC13X2_RF_CHAN_SPACING;
}

/**
 * @brief   Split a frequency in Hz into the two fields CMD_FS takes
 *
 * @param[in]   new_freq    the frequency in Hz
 * @param[out]  freq        its whole MHz
 * @param[out]  fract       the rest, in steps of 1/65536 MHz
 */
static inline void cc26x2_cc13x2_rf_freq_convert(uint32_t new_freq,
                                                 uint16_t *freq,
                                                 uint16_t *fract)
{
    /* convert to MHz, discarding any decimal */
    *freq = (uint16_t)(new_freq / MHZ(1));

    /* what is left over goes into the fractional part: the synthesizer is
     * tuned to (freq + fract / 0x10000) MHz, which is new_freq or very
     * close to it (SWCU185G, 25.3.3.1.5); the product needs 64 bits */
    const uint32_t diff = new_freq - ((uint32_t)*freq * MHZ(1));
    *fract = (uint16_t)(((uint64_t)diff * 0x10000) / MHZ(1));
}

/**
 * @brief   CMD_SYNC_START_RAT
 *
 * Synchronously start the RAT
 */
extern rfc_cmd_sync_start_rat_t cc26x2_cc13x2_rf_cmd_sync_start_rat;

/**
 * @brief   CMD_PROP_RADIO_DIV_SETUP
 *
 * Proprietary Mode Radio Setup Command for All Frequency Bands
 */
extern rfc_cmd_prop_radio_div_setup_t cc26x2_cc13x2_rf_cmd_prop_radio_div_setup;

/**
 * @brief   CMD_FS
 *
 * Frequency Synthesizer
 */
extern rfc_cmd_fs_t cc26x2_cc13x2_rf_cmd_fs;

/**
 * @brief   CMD_PROP_TX_ADV
 *
 * Proprietary Mode Advanced Transmit Command
 */
extern rfc_cmd_prop_tx_adv_t cc26x2_cc13x2_rf_cmd_prop_tx_adv;

/**
 * @brief   CMD_PROP_RX_ADV
 *
 * Proprietary Mode Advanced Receive Command
 */
extern rfc_cmd_prop_rx_adv_t cc26x2_cc13x2_rf_cmd_prop_rx_adv;

/**
 * @brief   CMD_PROP_RX_ADV for the ACK of a transmitted frame
 */
extern rfc_cmd_prop_rx_adv_t cc26x2_cc13x2_rf_cmd_prop_rx_ack;

/**
 * @brief   CMD_PROP_CS
 *
 * Proprietary Mode Carrier Sense Command
 */
extern rfc_cmd_prop_cs_t cc26x2_cc13x2_rf_cmd_prop_cs;

/**
 * @brief   CMD_FS_POWERDOWN, chained with @ref cc26x2_cc13x2_rf_cmd_sync_stop_rat
 *
 * Power down the frequency synthesizer
 */
extern rfc_cmd_fs_powerdown_t cc26x2_cc13x2_rf_cmd_fs_powerdown;

/**
 * @brief   CMD_SYNC_STOP_RAT
 *
 * Synchronously stop the RAT
 */
extern rfc_cmd_sync_stop_rat_t cc26x2_cc13x2_rf_cmd_sync_stop_rat;

/**
 * @brief   Prepare the RX queue and the command structures
 *
 * Nothing is sent to the RF Core.
 */
void cc26x2_cc13x2_rf_internal_init(void);

/**
 * @brief   Load the settings the radio starts with into the command
 *          structures: the default MR-FSK mode and the highest power of the
 *          standard PA
 *
 * Nothing is sent to the RF Core.
 */
void cc26x2_cc13x2_rf_settings_init(void);

/**
 * @brief   Apply the mode, the channel and the TX power
 *
 * They are the ones of the last calls of @ref cc26x2_cc13x2_rf_set_fsk_mode,
 * @ref cc26x2_cc13x2_rf_set_chan and @ref cc26x2_cc13x2_rf_set_tx_pwr.
 *
 * @pre     The radio is on and idle.
 *
 * @retval  0 on success
 * @retval  -EIO if the RF Core rejected the setup or it failed. The settings
 *          stay selected for the next setup or start of the radio
 */
int cc26x2_cc13x2_rf_run_setup(void);

/**
 * @brief   Start to power the radio up
 *
 * The RF Core takes a moment to boot: @ref cc26x2_cc13x2_rf_confirm_on tells
 * when the radio is ready.
 */
void cc26x2_cc13x2_rf_request_on(void);

/**
 * @brief   Check whether the radio is on, and carry on with its start
 *
 * Once the RF Core has booted this sets the radio up and tunes it. Call it
 * until it does not return -EAGAIN any more.
 *
 * @pre     @ref cc26x2_cc13x2_rf_request_on was called.
 *
 * @retval  0 if the radio is on
 * @retval  -EAGAIN if the radio is still starting
 * @retval  -EIO if the RF Core rejected the setup or it failed. The RF Core
 *          stays on. After a setup that failed, a later successful
 *          @ref cc26x2_cc13x2_rf_run_setup completes the start
 */
int cc26x2_cc13x2_rf_confirm_on(void);

/**
 * @brief   Start a CCA with the carrier sense command of the RF Core
 *
 * The result comes later, with the interrupt `CPE_IRQ_LAST_COMMAND_DONE`,
 * which the caller has to enable: the status of
 * @ref cc26x2_cc13x2_rf_cmd_prop_cs is then #RFC_PROP_DONE_IDLE for a clear
 * channel, and #RFC_PROP_DONE_BUSY or #RFC_PROP_DONE_BUSYTIMEOUT for a busy
 * one.
 *
 * @pre     RX is off.
 *
 * @retval  0 if the RF Core accepted the command
 * @retval  -EIO if it did not
 */
int cc26x2_cc13x2_rf_request_cca(void);

/**
 * @brief   Switch the radio off
 *
 * Ends what the radio is doing, powers the synthesizer down, stops the radio
 * timer and powers the RF Core off. cc26x2_cc13x2_rf_request_on() brings the
 * radio back with the same mode, channel and TX power.
 */
void cc26x2_cc13x2_rf_off(void);

/**
 * @brief   Start RX
 *
 * Does nothing if RX is already on.
 *
 * @retval  0 on success
 * @retval  -ENOBUFS if every receive buffer holds a frame
 * @retval  -EBUSY if another radio operation command is running
 * @retval  -EIO on any other error
 */
int cc26x2_cc13x2_rf_rx_start(void);

/**
 * @brief   Stop RX and wait until the radio is idle
 *
 * A frame being received is dropped. Does nothing if RX is not on.
 */
void cc26x2_cc13x2_rf_rx_stop(void);

/**
 * @brief   Stop RX and wait until the radio is idle, unless a frame is being
 *          received
 *
 * Does nothing if RX is not on.
 *
 * @retval  0 if RX is off
 * @retval  1 if a frame is being received. RX goes on as before
 * @retval  -EBUSY if a frame started just before the stop. RX stays on until
 *          the end of the frame, then it ends and has to be started again
 * @retval  -EIO on error
 */
int cc26x2_cc13x2_rf_rx_stop_unless_receiving(void);

/**
 * @brief   Check whether a frame is being received
 *
 * The receiver runs and its current RX entry is being written, from shortly
 * after the sync word until the end of the frame.
 *
 * @retval  true if a frame is being received
 * @retval  false otherwise
 */
bool cc26x2_cc13x2_rf_rx_receiving(void);

/**
 * @brief   Check whether RX is off, also when it has ended by itself
 *
 * @retval  true if the receive command is not running
 * @retval  false otherwise
 */
bool cc26x2_cc13x2_rf_rx_has_ended(void);

/**
 * @brief   Clear channel assessment by the receiver that is running
 *
 * Reads the RSSI of the receiver for the CCA duration and compares it with
 * the threshold set with @ref cc26x2_cc13x2_rf_set_cca_threshold. RX is not
 * touched, so a frame whose preamble is the energy on the channel is still
 * received. It takes up to the CCA duration, 160 us, and up to about
 * 560 us right after RX was started.
 *
 * @retval  1 if the channel is busy
 * @retval  0 if the channel is clear
 * @retval  -ENODEV if RX is not running or gave no RSSI: the channel has to
 *          be assessed with @ref cc26x2_cc13x2_rf_request_cca or with the
 *          CCA of @ref cc26x2_cc13x2_rf_request_transmit instead
 */
int cc26x2_cc13x2_rf_rx_cca(void);

/**
 * @brief   The oldest of the received frames that were not looked at yet
 *
 * The caller either keeps it with @ref cc26x2_cc13x2_rf_rx_keep or gives the
 * entry back by setting its status to #RFC_DATA_ENTRY_PENDING.
 *
 * @return  the entry of the frame
 * @retval  NULL if there is none
 */
rfc_data_entry_general_t *cc26x2_cc13x2_rf_rx_next(void);

/**
 * @brief   Keep a received frame until it is read
 *
 * The frame joins the frames that wait to be read, after the ones that are
 * already there.
 *
 * @param[in]   entry   entry from @ref cc26x2_cc13x2_rf_rx_next
 *
 * @retval  true if the frame is kept
 * @retval  false if no more frames can be kept; the entry is not changed
 */
bool cc26x2_cc13x2_rf_rx_keep(rfc_data_entry_general_t *entry);

/**
 * @brief   The oldest of the frames that wait to be read
 *
 * @retval  NULL if no frame waits
 * @return  the entry of the frame
 */
rfc_data_entry_general_t *cc26x2_cc13x2_rf_recv(void);

/**
 * @brief   Give the entry of a frame that waits to be read back to the RX
 *          queue
 *
 * @param[in]   entry   entry that was kept with
 *                      @ref cc26x2_cc13x2_rf_rx_keep
 */
void cc26x2_cc13x2_rf_rx_release(rfc_data_entry_general_t *entry);

/**
 * @brief   Give all the entries back to the RX queue, also the ones with a
 *          frame that nobody has looked at yet
 *
 * @pre     RX is off.
 */
void cc26x2_cc13x2_rf_rx_release_all(void);

/**
 * @brief   Write the PSDU of a frame into the transmit buffer
 *
 * @param[in]   iolist  the frame, without the FCS
 *
 * @retval  0 on success
 * @retval  -EOVERFLOW if the frame is too long
 */
int cc26x2_cc13x2_rf_write(const iolist_t *iolist);

/**
 * @brief   Read back the start of the PSDU written with
 *          @ref cc26x2_cc13x2_rf_write
 *
 * @param[out]  dst     Destination buffer.
 * @param[in]   len     Number of bytes to read.
 *
 * @return  Number of bytes read, less than @p len if the PSDU is shorter.
 */
size_t cc26x2_cc13x2_rf_tx_psdu_read(uint8_t *dst, size_t len);

/**
 * @brief   Write the PSDU of an ACK frame into the transmit buffer of the
 *          ACKs
 *
 * The frame written with @ref cc26x2_cc13x2_rf_write is not touched: it may
 * be waiting for a retransmission.
 *
 * @param[in]   iolist  the ACK frame, without the FCS
 *
 * @retval  0 on success
 * @retval  -EOVERFLOW if the frame is too long
 */
int cc26x2_cc13x2_rf_write_ack(const iolist_t *iolist);

/**
 * @brief   Ask the RF Core to transmit the frame in the transmit buffer
 *
 * @pre     RX is off and the frame was written with
 *          @ref cc26x2_cc13x2_rf_write.
 *
 * @param[in]   cca         perform a CCA first and only transmit if the
 *                          channel is clear
 * @param[in]   wait_ack    receive after the frame, for the time an ACK has
 *                          to come in; what is received is found with
 *                          @ref cc26x2_cc13x2_rf_rx_next
 *
 * @retval  0 if the RF Core accepted the request
 * @retval  -EBUSY if another radio operation is running or, with
 *          @p wait_ack, if every receive buffer holds a frame
 * @retval  -EIO on any other error
 */
int cc26x2_cc13x2_rf_request_transmit(bool cca, bool wait_ack);

/**
 * @brief   Ask the RF Core to transmit the ACK frame at a given time, without
 *          CCA
 *
 * The RF Core starts the transmission by itself at @p start_time, or at once
 * if that time has passed.
 *
 * @pre     RX is off and the frame was written with
 *          @ref cc26x2_cc13x2_rf_write_ack.
 *
 * @param[in]   start_time  RAT time, from @ref cc26x2_cc13x2_rf_ack_start_time
 *
 * @retval  0 if the RF Core accepted the request
 * @retval  -EBUSY if another radio operation is running
 * @retval  -EIO on any other error
 */
int cc26x2_cc13x2_rf_request_transmit_ack(uint32_t start_time);

/**
 * @brief   State of the transmission requested with
 *          @ref cc26x2_cc13x2_rf_request_transmit or
 *          @ref cc26x2_cc13x2_rf_request_transmit_ack
 *
 * @param[in]   cca         the value given to the request, false for an ACK
 * @param[in]   wait_ack    the value given to the request, false for an ACK
 *
 * @retval  0 if the frame was sent and, with @p wait_ack, the wait for its
 *          ACK is over
 * @retval  -EAGAIN if the transmission has not ended
 * @retval  -EBUSY if the channel was busy and nothing was sent
 * @retval  -ECANCELED if the ACK was cut before its start time, see
 *          @ref cc26x2_cc13x2_rf_abort_transmit
 * @retval  -EIO on error
 */
int cc26x2_cc13x2_rf_tx_chain_state(bool cca, bool wait_ack);

/**
 * @brief   End the transmission requested with
 *          @ref cc26x2_cc13x2_rf_request_transmit or
 *          @ref cc26x2_cc13x2_rf_request_transmit_ack at once
 *
 * The carrier sense, the frame, the wait for its ACK or the ACK frame is cut
 * short, within 220 us in every case measured. If the RF Core does not end it,
 * this returns after about 12 ms.
 *
 * @param[in]   cca         the value given to the request, false for an ACK
 * @param[in]   wait_ack    the value given to the request, false for an ACK
 *
 * @retval  0 if the frame had already been sent
 * @retval  -EAGAIN if the RF Core does not end the transmission
 * @retval  <0 if the frame was not sent, or not to its end, see
 *          @ref cc26x2_cc13x2_rf_tx_chain_state
 */
int cc26x2_cc13x2_rf_abort_transmit(bool cca, bool wait_ack);

/**
 * @brief   Time at which the ACK of a received frame starts
 *
 * The ACK is on the air AIFS after the last symbol of the frame (IEEE Std
 * 802.15.4-2024, 6.6.3.3 and 11.2.3), 1 ms for the SUN PHYs, in the current
 * MR-FSK mode.
 *
 * @param[in]   rx_time     RAT time stamp the RF Core appended to the frame
 * @param[in]   frame_len   Frame Length field of the PHR of the frame: the
 *                          PSDU with its FCS
 *
 * @return  the start time for @ref cc26x2_cc13x2_rf_request_transmit_ack, in
 *          RAT ticks, or the current RAT time if that start time has passed
 */
uint32_t cc26x2_cc13x2_rf_ack_start_time(uint32_t rx_time, uint16_t frame_len);

/**
 * @brief   Set the CCA threshold
 *
 * @param[in]   threshold   level in dBm from which the channel counts as busy
 */
void cc26x2_cc13x2_rf_set_cca_threshold(int8_t threshold);

/**
 * @brief   Set the channel
 *
 * Nothing is sent to the RF Core, see @ref cc26x2_cc13x2_rf_run_setup.
 *
 * @pre     @ref cc26x2_cc13x2_rf_chan_is_valid is true for @p channel.
 *
 * @param[in]   channel     channel number, one of the selected band
 */
void cc26x2_cc13x2_rf_set_chan(uint16_t channel);

/**
 * @brief   Set the TX power
 *
 * The power is the highest one of the table of the standard PA that is not
 * above @p pow, or the lowest one if @p pow is below the table. With
 * #CONFIG_CC26X2_CC13X2_RF_PA20 a power above the table comes from the 20 dBm
 * PA, which has a setting for every dBm up to 20.
 *
 * The table of the standard PA goes up to 13 dBm. With
 * #CONFIG_CC26XX_CC13XX_FORCE_VDDR_HH it goes up to 14 dBm, if the CCFG in the
 * MCU was written with that option too.
 *
 * Nothing is sent to the RF Core, see @ref cc26x2_cc13x2_rf_run_setup.
 *
 * @param[in]   pow     TX power in dBm
 */
void cc26x2_cc13x2_rf_set_tx_pwr(int16_t pow);

/**
 * @brief   Select the MR-FSK mode
 *
 * The modes are the 2-FSK settings that TI provides for these MCUs, except for
 * the preamble:
 *
 * | Symbol rate  | Modulation index | `mod_idx` | Deviation | Preamble |
 * |:------------ |:---------------- |:--------- |:--------- |:-------- |
 * | 50 ksym/s    | 0.5              | 32        | 12.5 kHz  | 8 octets |
 * | 50 ksym/s    | 1.0              | 64        | 25 kHz    | 8 octets |
 * | 100 ksym/s   | 0.5              | 32        | 25 kHz    | 8 octets |
 * | 100 ksym/s   | 1.0              | 64        | 50 kHz    | 8 octets |
 * | 150 ksym/s   | 0.5              | 32        | 37.5 kHz  | 8 octets |
 * | 200 ksym/s   | 0.5              | 32        | 50 kHz    | 8 octets |
 * | 200 ksym/s   | 1.0              | 64        | 100 kHz   | 8 octets |
 * | 300 ksym/s   | 0.5              | 32        | 75 kHz    | 8 octets |
 *
 * The radio starts in the mode of 200 ksym/s with modulation index 1.0, the
 * default of the stack.
 *
 * Nothing is sent to the RF Core, see @ref cc26x2_cc13x2_rf_run_setup.
 *
 * @param[in]   srate       Symbol rate.
 * @param[in]   mod_idx     Modulation index, in 1/64 (32 is 0.5, 64 is 1.0).
 *
 * @retval  0 on success
 * @retval  -EINVAL if there is no mode for these parameters, nothing changes
 *          then
 */
int cc26x2_cc13x2_rf_set_fsk_mode(ieee802154_mr_fsk_srate_t srate, uint8_t mod_idx);

/**
 * @brief   Copy PSDU bytes between a frame buffer of the RF Core and the
 *          upper layer, reversing the bit order of every byte.
 *
 * In its IEEE 802.15.4g mode the RF Core sends and receives every byte MSB
 * first. IEEE 802.15.4g sends the PHR MSB first but the PSDU LSB first, so
 * the PSDU has to be bit-reversed on its way in and out.
 *
 * SWCU185G, section 25.10.5.2.1, note: "The IEEE 802.15.4g PHY header must be
 * presented MSB first to the RF Core. In IEEE 802.15.4g specification, the
 * payload part is LSb first, however the payload length info in physical layer
 * header (PHR) is MSb first. This means that the payload needs to be flipped
 * in the System CPU. This can be achieved with the System CPU assembly
 * instruction RBIT."
 *
 * @param[out]  dst     Destination buffer.
 * @param[in]   src     Source buffer.
 * @param[in]   len     Number of bytes to copy.
 */
static inline void cc26x2_cc13x2_rf_copy_psdu(uint8_t *dst, const uint8_t *src, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        /* RBIT reverses the 32 bits of a register */
        dst[i] = (uint8_t)(__RBIT(src[i]) >> 24);
    }
}

#ifdef __cplusplus
} /* end extern "C" */
#endif

/** @} */
