/*
 * SPDX-FileCopyrightText: 2017 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @defgroup    net_lora LoRa modulation
 * @ingroup     net
 * @brief       LoRa modulation header definitions
 * @{
 *
 * @file
 * @brief       LoRa modulation header definitions
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "modules.h"
#include "time_units.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup net_lora_conf  LoRa modulation compile configurations
 * @ingroup  config
 * @{
 */
#ifndef LORA_FREQUENCY_RESOLUTION_NANOHERTZ_DEFAULT
/**
 * @brief Frequency resolution in nano Hz
 *
 * This is the same as `(32 * 10^15) >> 19`
 */
#define LORA_FREQUENCY_RESOLUTION_NANOHERTZ_DEFAULT      61035156250
#endif

/** @brief Preamble length, same for Tx and Rx
 *
 * Configure preamble used in LoRa frame. Each LoRa frame begins with a
 * preamble. It starts with a series of upchirps to cover the whole frequency
 * band of the particular channel assigned. The last two upchirps encode the
 * sync word. Sync word is used to differentiate between LoRa transmissions that
 * use the same frequency bands. The sync word is followed by two and a quarter
 * downchirps, for a duration of 2.25 symbols. The total duration of this
 * preamble can be configured between 10.25 and 65,539.25 symbol hence the value
 * can range from 8 to 65537.
*/
#ifndef CONFIG_LORA_PREAMBLE_LENGTH_DEFAULT
#define CONFIG_LORA_PREAMBLE_LENGTH_DEFAULT         (8U)
#endif

/** @brief Symbol timeout period in symbols
 *
 * Configure symbol time out in terms of number of symbols. One symbol has a
 * length in time of (2^SF)/BW seconds.
*/
#ifndef CONFIG_LORA_SYMBOL_TIMEOUT_DEFAULT
#define CONFIG_LORA_SYMBOL_TIMEOUT_DEFAULT          (10U)
#endif

/** @brief Set channel bandwidth
 *
 * Configure the channel bandwidth. Refer to country specific regulation on
 * channel usage to identify the correct bandwidth.
*/
#if IS_ACTIVE(CONFIG_LORA_BW_DEFAULT_125)
#define CONFIG_LORA_BW_DEFAULT                      (LORA_BW_125_KHZ)
#elif IS_ACTIVE(CONFIG_LORA_BW_DEFAULT_250)
#define CONFIG_LORA_BW_DEFAULT                      (LORA_BW_250_KHZ)
#elif IS_ACTIVE(CONFIG_LORA_BW_DEFAULT_500)
#define CONFIG_LORA_BW_DEFAULT                      (LORA_BW_500_KHZ)
#elif IS_ACTIVE(CONFIG_LORA_BW_DEFAULT_200)
#define CONFIG_LORA_BW_DEFAULT                      (LORA_BW_200_KHZ)
#elif IS_ACTIVE(CONFIG_LORA_BW_DEFAULT_400)
#define CONFIG_LORA_BW_DEFAULT                      (LORA_BW_400_KHZ)
#elif IS_ACTIVE(CONFIG_LORA_BW_DEFAULT_800)
#define CONFIG_LORA_BW_DEFAULT                      (LORA_BW_800_KHZ)
#elif IS_ACTIVE(CONFIG_LORA_BW_DEFAULT_1600)
#define CONFIG_LORA_BW_DEFAULT                      (LORA_BW_1600_KHZ)
#endif

#ifndef CONFIG_LORA_BW_DEFAULT
#define CONFIG_LORA_BW_DEFAULT                      (LORA_BW_125_KHZ)
#endif

/** @brief Set Spreading Factor (SF)
 *
 * Configure Spreading Factor (SF). SF denotes the amount of spreading code
 * applied to the original data signal. A larger SF increases the time on air,
 * which increases energy consumption, reduces the data rate, and improves
 * communication range. Each step up in spreading factor effectively doubles the
 * time on air to transmit the same amount of data. Refer to country specific
 * air time usage regulations before varying the SF. To calculate air time refer
 * https://www.loratools.nl/#/airtime .
*/
#if IS_ACTIVE(CONFIG_LORA_SF_DEFAULT_SF6)
#define CONFIG_LORA_SF_DEFAULT                      (LORA_SF6)
#elif IS_ACTIVE(CONFIG_LORA_SF_DEFAULT_SF7)
#define CONFIG_LORA_SF_DEFAULT                      (LORA_SF7)
#elif IS_ACTIVE(CONFIG_LORA_SF_DEFAULT_SF8)
#define CONFIG_LORA_SF_DEFAULT                      (LORA_SF8)
#elif IS_ACTIVE(CONFIG_LORA_SF_DEFAULT_SF9)
#define CONFIG_LORA_SF_DEFAULT                      (LORA_SF9)
#elif IS_ACTIVE(CONFIG_LORA_SF_DEFAULT_SF10)
#define CONFIG_LORA_SF_DEFAULT                      (LORA_SF10)
#elif IS_ACTIVE(CONFIG_LORA_SF_DEFAULT_SF11)
#define CONFIG_LORA_SF_DEFAULT                      (LORA_SF11)
#elif IS_ACTIVE(CONFIG_LORA_SF_DEFAULT_SF12)
#define CONFIG_LORA_SF_DEFAULT                      (LORA_SF12)
#endif

#ifndef CONFIG_LORA_SF_DEFAULT
#define CONFIG_LORA_SF_DEFAULT                      (LORA_SF7)
#endif

/** @brief Set Coding Rate (CR)
 *
 * Configure Coding Rate (CR). CR denotes the implementation of forward error
 * correction (FEC). This may be done by encoding 4-bit data with redundancies
 * into 5-bit, 6-bit, 7-bit, or 8-bit. Coding Rate (CR) value need to be
 * adjusted according to conditions of the channel used for data transmission.
 * If there are too many interferences in the channel, then it’s recommended to
 * increase the value of CR. However, the rise in CR value will also increase
 * the duration for the transmission. Refer to country specific air time usage
 * regulations before varying the CR. To calculate air time refer
 * https://www.loratools.nl/#/airtime .
*/
#if IS_ACTIVE(CONFIG_LORA_CR_DEFAULT_CR_4_5)
#define CONFIG_LORA_CR_DEFAULT                      (LORA_CR_4_5)
#elif IS_ACTIVE(CONFIG_LORA_CR_DEFAULT_CR_4_6)
#define CONFIG_LORA_CR_DEFAULT                      (LORA_CR_4_6)
#elif IS_ACTIVE(CONFIG_LORA_CR_DEFAULT_CR_4_7)
#define CONFIG_LORA_CR_DEFAULT                      (LORA_CR_4_7)
#elif IS_ACTIVE(CONFIG_LORA_CR_DEFAULT_CR_4_8)
#define CONFIG_LORA_CR_DEFAULT                      (LORA_CR_4_8)
#elif IS_ACTIVE(CONFIG_LORA_CR_DEFAULT_CR_LI_4_5)
#define CONFIG_LORA_CR_DEFAULT                      (LORA_CR_LI_4_5)
#elif IS_ACTIVE(CONFIG_LORA_CR_DEFAULT_CR_LI_4_6)
#define CONFIG_LORA_CR_DEFAULT                      (LORA_CR_LI_4_6)
#elif IS_ACTIVE(CONFIG_LORA_CR_DEFAULT_CR_LI_4_8)
#define CONFIG_LORA_CR_DEFAULT                      (LORA_CR_LI_4_8)
#endif

#ifndef CONFIG_LORA_CR_DEFAULT
#define CONFIG_LORA_CR_DEFAULT                      (LORA_CR_4_5)
#endif

/** @brief Set this to 1 to enable inverted I/Q mode
 *
 * Enable this to invert the IQ signals used in RF modulation circuit. For more
 * information on I/Q modulation technique visit http://www.ni.com/tutorial/4805/en/
*/
#ifdef DOXYGEN
#define CONFIG_LORA_IQ_INVERTED_DEFAULT
#endif

/** @brief Set this to 1 to enable frequency hopping
 *
 * If Frequency hopping spread spectrum (FHSS) is enabled a portion of each LoRa
 * packet is transmitted on each hopping channel from a look up table of
 * frequencies managed by the host microcontroller.
*/
#ifdef DOXYGEN
#define CONFIG_LORA_FREQUENCY_HOPPING_DEFAULT
#endif

/** @brief Frequency hopping period in symbols
 *
 * Configure the hopping period, in symbols, time which each transmission will
 * dwell in any given channel. One symbol has a length in time of (2^SF)/BW
 * seconds.
*/
#ifndef CONFIG_LORA_FREQUENCY_HOPPING_PERIOD_DEFAULT
#define CONFIG_LORA_FREQUENCY_HOPPING_PERIOD_DEFAULT (0U)
#endif

/** @brief Set this to 1 to enable fixed header length mode (implicit header)
 *
 * If fixed header length mode ( implicit header mode) is enabled, PHY header
 * (`PHDR`) in LoRa frame is discarded. For more information, refer to the
 * section "LoRa frame structure" in this
 * <a href="https://link.springer.com/article/10.1186/s13638-019-1542-x">publication</a>
*/
#ifdef DOXYGEN
#define CONFIG_LORA_FIXED_HEADER_LEN_MODE_DEFAULT
#endif

/**
* @brief    Enable/disable payload CRC, optional
*/
#ifdef DOXYGEN
#define CONFIG_LORA_PAYLOAD_CRC_OFF_DEFAULT
#endif

/** @brief Configure payload length
 *
 * Configure the length of payload. The configuration is unused when using
 * explicit header mode ( @ref CONFIG_LORA_FIXED_HEADER_LEN_MODE_DEFAULT ) as
 * `PHDR` carries the length information.
*/
#ifndef CONFIG_LORA_PAYLOAD_LENGTH_DEFAULT
#define CONFIG_LORA_PAYLOAD_LENGTH_DEFAULT          (0U)
#endif
/** @} */

/**
 * @name    LoRa syncword values for network types
 * @{
 */
#define LORA_SYNCWORD_PUBLIC           (0x34)  /**< Syncword used for public networks */
#define LORA_SYNCWORD_PRIVATE          (0x12)  /**< Syncword used for private networks */
/* see https://lora-developers.semtech.com/documentation/tech-papers-and-guides/physical-layer-proposal-2.4ghz */
#define LORA_SYNCWORD_ISM2400_PUBLIC   (0x21)  /**< Syncword used for public networks on ISM2400 */
/** @} */

/**
 * @name    LoRa 2.4Ghz band frequency definitions
 *
 * See https://lora-developers.semtech.com/documentation/tech-papers-and-guides/physical-layer-proposal-2.4ghz/
 * @{
 */
#define LORA_ISM2400_FREQUENCY_LOW             2400000000   /**< lowest frequency ISM24000 band */
#define LORA_ISM2400_FREQUENCY_HIGH            2500000000   /**< highest frequency ISM24000 band */
/** @} */

/**
 * @name    LoRa modulation available values
 * @{
 */
/**
 * @brief   LoRa modulation bandwidth.
 */
typedef enum {
    LORA_BW_125_KHZ = 0,               /**< 125 kHz bandwidth */
    LORA_BW_250_KHZ,                   /**< 250 kHz bandwidth */
    LORA_BW_500_KHZ,                   /**< 500 kHz bandwidth */
    LORA_BW_200_KHZ,                   /**< 200 kHz bandwidth, only 2.4Ghz */
    LORA_BW_400_KHZ,                   /**< 400 kHz bandwidth, only 2.4Ghz */
    LORA_BW_800_KHZ,                   /**< 800 kHz bandwidth, only 2.4Ghz  */
    LORA_BW_1600_KHZ,                  /**< 1600 kHz bandwidth, only 2.4Ghz  */
    LORA_BW_7_8_KHZ,                   /**< 7.8 kHz bandwidth, only sub-GHz */
    LORA_BW_10_4_KHZ,                  /**< 10.4 kHz bandwidth, only sub-GHz */
    LORA_BW_15_6_KHZ,                  /**< 15.6 kHz bandwidth, only sub-GHz */
    LORA_BW_20_8_KHZ,                  /**< 20.8 kHz bandwidth, only sub-GHz */
    LORA_BW_31_25_KHZ,                 /**< 31.25 kHz bandwidth, only sub-GHz */
    LORA_BW_41_7_KHZ,                  /**< 41.7 kHz bandwidth, only sub-GHz */
    LORA_BW_62_5_KHZ,                  /**< 62.5 kHz bandwidth, only sub-GHz */
} lora_bw_t;

/**
 * @brief   LoRa modulation spreading factor rate
 */
enum {
    LORA_SF5 = 5,                      /**< spreading factor 5, sx126x and sx1280 */
    LORA_SF6,                          /**< spreading factor 6 */
    LORA_SF7,                          /**< spreading factor 7 */
    LORA_SF8,                          /**< spreading factor 8 */
    LORA_SF9,                          /**< spreading factor 9 */
    LORA_SF10,                         /**< spreading factor 10 */
    LORA_SF11,                         /**< spreading factor 11 */
    LORA_SF12                          /**< spreading factor 12 */
};

/**
 * @brief   LoRa modulation error coding rate.
 */
enum {
    LORA_CR_4_5 = 1,                   /**< coding rate 4/5 */
    LORA_CR_4_6,                       /**< coding rate 4/6 */
    LORA_CR_4_7,                       /**< coding rate 4/7 */
    LORA_CR_4_8,                       /**< coding rate 4/8 */
    LORA_CR_LI_4_5,                    /**< coding rate long interleaving 4/5 */
    LORA_CR_LI_4_6,                    /**< coding rate long interleaving 4/6 */
    LORA_CR_LI_4_8                     /**< coding rate long interleaving 4/8 */
};
/** @} */

/**
 * @brief   Returns the frequency of a LoRa modulation bandwidth
 *
 * @param[in] bw    LoRa modulation bandwidth, LORA_BW_*
 *
 * @return  the bandwidth in Hz
 * @retval  0 if @p bw is unknown
 */
static inline uint32_t lora_bw_to_hz(lora_bw_t bw)
{
    switch (bw) {
    case LORA_BW_7_8_KHZ:
        return 7812;
    case LORA_BW_10_4_KHZ:
        return 10417;
    case LORA_BW_15_6_KHZ:
        return 15625;
    case LORA_BW_20_8_KHZ:
        return 20833;
    case LORA_BW_31_25_KHZ:
        return 31250;
    case LORA_BW_41_7_KHZ:
        return 41667;
    case LORA_BW_62_5_KHZ:
        return 62500;
    case LORA_BW_125_KHZ:
        return 125000;
    case LORA_BW_200_KHZ:
        return 203125;
    case LORA_BW_250_KHZ:
        return 250000;
    case LORA_BW_400_KHZ:
        return 406250;
    case LORA_BW_500_KHZ:
        return 500000;
    case LORA_BW_800_KHZ:
        return 812500;
    case LORA_BW_1600_KHZ:
        return 1625000;
    default:
        return 0;
    }
}

/**
 * @brief   Returns the duration of LoRa symbols
 *
 * A symbol lasts 2^SF / BW, see the section 6.1.4 "LoRa Time-on-Air" of the
 * SX1261/2 datasheet.
 *
 * @param[in] sf        spreading factor, LORA_SF*
 * @param[in] bw        bandwidth
 * @param[in] symbols   number of symbols
 *
 * @return  the duration of @p symbols symbols, in microseconds
 * @retval  0 if @p bw is unknown
 */
static inline uint32_t lora_symbol_to_usec(uint8_t sf, lora_bw_t bw, uint16_t symbols)
{
    uint32_t bw_hz = lora_bw_to_hz(bw);

    if (bw_hz == 0) {
        return 0;
    }
    return ((uint64_t)symbols * (1UL << sf) * US_PER_SEC) / bw_hz;
}

/**
 * @brief   Tells whether a LoRa modulation needs the low data rate
 *          optimization, which is required from 16 ms per symbol
 *
 * @param[in] sf    spreading factor, LORA_SF*
 * @param[in] bw    bandwidth
 *
 * @retval  true if the symbols last 16 ms or more
 * @retval  false otherwise
 */
static inline bool lora_ldro_required(uint8_t sf, lora_bw_t bw)
{
    return lora_symbol_to_usec(sf, bw, 1) >= (16 * US_PER_MS);
}

/**
 * @brief   Computes the time on air of a LoRa packet
 *
 * The formula is the one of the section 4.1.1.7 "Time on air" of the
 * SX1276/77/78/79 datasheet and of the section 6.1.4 "LoRa Time-on-Air" of the
 * SX1261/2 datasheet, which also covers the spreading factors 5 and 6.
 *
 * @param[in] len               length of the payload, in bytes
 * @param[in] sf                spreading factor, LORA_SF*
 * @param[in] bw                bandwidth
 * @param[in] cr                coding rate, LORA_CR_4_5 to LORA_CR_4_8
 * @param[in] preamble_len      length of the preamble, in symbols
 * @param[in] implicit_header   true without the LoRa header
 * @param[in] crc               true with the CRC of the payload
 * @param[in] ldro              true with the low data rate optimization,
 *                              see @ref lora_ldro_required
 *
 * @return  the time on air, in microseconds
 * @retval  0 if @p bw is unknown
 */
static inline uint32_t lora_time_on_air_us(size_t len, uint8_t sf, lora_bw_t bw, uint8_t cr,
                                           uint16_t preamble_len, bool implicit_header,
                                           bool crc, bool ldro)
{
    uint32_t bw_hz = lora_bw_to_hz(bw);
    if (bw_hz == 0) {
        return 0;
    }

    /* the spreading factors 5 and 6 have a longer preamble and no extra
     * 8 bits in the payload */
    bool low_sf = (sf < LORA_SF7);
    int32_t crc_bits = crc ? 16 : 0;
    int32_t header_bits = implicit_header ? 0 : 20;
    int32_t extra_bits = low_sf ? 0 : 8;
    /* in quarters of symbol: the preamble lasts preamble_len + 6.25 symbols
     * with SF5 and SF6, preamble_len + 4.25 symbols otherwise */
    uint32_t preamble_quarters = ((uint32_t)preamble_len * 4) + (low_sf ? 25 : 17);

    int32_t num = (8 * (int32_t)len) + crc_bits - (4 * sf) + extra_bits + header_bits;
    int32_t den = 4 * (sf - (ldro ? 2 : 0));
    uint32_t payload_symbols = 8;
    if (num > 0) {
        /* rounded up */
        payload_symbols += ((num + den - 1) / den) * (cr + 4);
    }

    uint64_t quarters = preamble_quarters + ((uint64_t)payload_symbols * 4);

    return (quarters * (1UL << sf) * US_PER_SEC) / (4 * (uint64_t)bw_hz);
}

#ifdef __cplusplus
}
#endif

/** @} */
