/*
 * SPDX-FileCopyrightText: 2021 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @defgroup    drivers_sx126x SX1261/2/8 and LLCC68 LoRa radio driver
 * @ingroup     drivers_netdev
 * @brief       Driver for the SX1261/2/8 and LLCC68 LoRa radio device
 *
 * @{
 *
 * @file
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include <assert.h>

#include_next "sx126x.h"

#include "net/lora.h"
#include "net/netdev.h"

#include "periph/gpio.h"
#include "periph/spi.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(DOXYGEN)
/**
 * @brief   Configure the LoRa sync word
 *
 * The sync word for sx126x is 16 bits long.
 * Private networks should use 0x1424.
 * Public networks should use 0x3444.
 * Using the driver API you only configure 2 nibbles Y and Z to form a sync word 0xY4Z4.
 * The default chip value is 0x12 (0x1424).
 *
 * See https://blog.classycode.com/lora-sync-word-compatibility-between-sx127x-and-sx126x-460324d1787a
 * for more information and a comparison with sx127x.
 */
#  define CONFIG_SX126X_DEFAULT_SYNC_WORD       0x12
#endif

/**
 * @brief   Minimum LPA transmission power
 */
#define SX126X_RF_LPA_MIN_POWER     (-17)

/**
 * @brief   Maximum LPA transmission power
 */
#define SX126X_RF_LPA_MAX_POWER     (14)

/**
 * @brief   Minimum HPA transmission power
 */
#define SX126X_RF_HPA_MIN_POWER     (-9)

/**
 * @brief   Maximum HPA transmission power
 */
#define SX126X_RF_HPA_MAX_POWER     (22)

/**
 * * @note Forward declaration of the SX126x device descriptor
 */
typedef struct sx126x sx126x_t;

/**
 * @brief RF switch states
 */
typedef enum {
    SX126X_RF_MODE_RX,
    SX126X_RF_MODE_TX_LPA,
    SX126X_RF_MODE_TX_HPA,
} sx126x_rf_mode_t;

/**
 * @brief   Whether there's only one variant of this driver at compile time or
 * not.
 */
#define SX126X_SINGLE ((            \
                          IS_USED(MODULE_SX1261) \
                        + IS_USED(MODULE_SX1262) \
                        + IS_USED(MODULE_SX1268) \
                        + IS_USED(MODULE_LLCC68) \
                        + IS_USED(MODULE_SX126X_STM32WL) \
                        ) == 1)

/**
 * @brief   Used to identify if its a generic SPI module
 */
#if (IS_USED(MODULE_SX1261) || IS_USED(MODULE_SX1262) || \
     IS_USED(MODULE_SX1268) || IS_USED(MODULE_LLCC68))
#define SX126X_SPI    1
#endif

/**
 * @brief   Variant of the SX126x driver.
 */
typedef enum {
    SX126X_TYPE_SX1261,
    SX126X_TYPE_SX1262,
    SX126X_TYPE_SX1268,
    SX126X_TYPE_LLCC68,
    SX126X_TYPE_STM32WL,
} sx126x_type_t;

/**
 * @brief   Dio2 pin mode
 */
typedef enum {
    SX126X_DIO2_UNUSED,     /**< Not used */
    SX126X_DIO2_IRQ,        /**< IRQ pin (ToDo) */
    SX126X_DIO2_RF_SWITCH,  /**< RF switch control pin */
} sx126x_dio2_mode_t;

/**
 * @brief   Dio3 pin mode
 */
typedef enum {
    SX126X_DIO3_UNUSED,     /**< Not used */
    SX126X_DIO3_IRQ,        /**< IRQ pin (ToDo) */
    SX126X_DIO3_TCXO,       /**< TCXO control pin */
} sx126x_dio3_mode_t;

/**
 * @brief   Mask of all available interrupts
 */
#define SX126X_IRQ_MASK_ALL     (SX126X_IRQ_TX_DONE | SX126X_IRQ_RX_DONE | \
                                 SX126X_IRQ_PREAMBLE_DETECTED | SX126X_IRQ_SYNC_WORD_VALID | \
                                 SX126X_IRQ_HEADER_VALID | SX126X_IRQ_HEADER_ERROR | \
                                 SX126X_IRQ_CRC_ERROR | SX126X_IRQ_CAD_DONE | \
                                 SX126X_IRQ_CAD_DETECTED | SX126X_IRQ_TIMEOUT)

/**
 * @brief   Device initialization parameters
 */
typedef struct {
    spi_t spi;                          /**< SPI device */
    gpio_t nss_pin;                     /**< SPI NSS pin */
    gpio_t reset_pin;                   /**< Reset pin */
    gpio_t busy_pin;                    /**< Busy pin */
    gpio_t dio1_pin;                    /**< Dio1 pin */
#if IS_USED(MODULE_SX126X_DIO2)
    sx126x_dio2_mode_t dio2_mode;       /**< Dio2 mode */
#endif
#if IS_USED(MODULE_SX126X_DIO3)
    sx126x_dio3_mode_t dio3_mode;       /**< Dio3 mode */
    struct {
        unsigned tcxo_volt    :8;   /**< TCXO voltage (see sx126x_tcxo_ctrl_voltages_t)*/
        unsigned tcxo_timeout :24;  /**< TCXO timeout to wait for 32MHz coming from TXC0,
                                         Delay duration = Delay(23:0) * 15.625 μs */
    } dio3_arg;
#endif
    sx126x_reg_mod_t regulator;         /**< Power regulator mode */
    sx126x_type_t type;                 /**< Variant of sx126x */
    /**
     * @ brief  Interface to get the PA configuration.
     *
     * @return pointer to the stored PA configuration
     * @retval NULL if no configuration is feasible for the given TX power
     */
    const sx126x_pa_cfg_params_t* (*get_pa_config)(sx126x_t *dev, int8_t tx_power_dbm);
#if IS_USED(MODULE_SX126X_RF_SWITCH)
    /**
     * @ brief  Interface to set RF switch parameters
     */
    void(*set_rf_mode)(sx126x_t *dev, sx126x_rf_mode_t rf_mode);
    sx126x_rf_mode_t tx_pa_mode;        /**< Power amplifier TX operating mode*/
#endif
} sx126x_params_t;

/**
 * @brief   Device descriptor for the driver
 */
struct sx126x {
    netdev_t netdev;                        /**< Netdev parent struct */
    sx126x_params_t *params;                /**< Initialization parameters */
    sx126x_pkt_params_lora_t pkt_params;    /**< Lora packet parameters */
    sx126x_mod_params_lora_t mod_params;    /**< Lora modulation parameters */
    uint32_t channel;                       /**< Current channel frequency (in Hz) */
    uint16_t rx_timeout;                    /**< Rx Timeout in terms of symbols */
    bool rx_continuous;                     /**< Stay in RX after a received frame */
    bool radio_sleep;                       /**< Radio sleep status */
};

/**
 * @brief   Get the nominal LPA configuration for SX1261 based variants
 *
 * @return pointer to the nominal LPA configuration
 */
const sx126x_pa_cfg_params_t *sx126x_get_nominal_lpa_config(void);

/**
 * @brief   Get the nominal HPA configuration for SX1262 based variants
 *
 * @return pointer to the nominal HPA configuration
 */
const sx126x_pa_cfg_params_t *sx126x_get_nominal_hpa_config(void);

/**
 * @brief   Get the nominal HPA configuration for SX1268 based variants
 *
 * @return pointer to the nominal HPA configuration
 */
const sx126x_pa_cfg_params_t *sx1268_get_nominal_hpa_config(void);

/**
 * @brief Check whether a given transmission power is valid when using LPA
 *
 * @param[in] tx_power_dbm      Transmission power
 *
 * @return true if the power is valid, false otherwise
 */
static inline bool sx126x_lpa_power_is_valid(int8_t tx_power_dbm)
{
    return ((tx_power_dbm >= SX126X_RF_LPA_MIN_POWER) &&
            (tx_power_dbm <= SX126X_RF_LPA_MAX_POWER));
}

/**
 * @brief Check whether a given transmission power is valid when using HPA
 *
 * @param[in] tx_power_dbm      Transmission power
 *
 * @return true if the power is valid, false otherwise
 */
static inline bool sx126x_hpa_power_is_valid(int8_t tx_power_dbm)
{
    return ((tx_power_dbm >= SX126X_RF_HPA_MIN_POWER) &&
            (tx_power_dbm <= SX126X_RF_HPA_MAX_POWER));
}

/**
 * @brief   Setup the radio device
 *
 * @param[in] dev                       Device descriptor
 * @param[in] params                    Parameters for device initialization
 * @param[in] index                     Index of @p params in a global parameter struct array.
 *                                      If initialized manually, pass a unique identifier instead.
 */
void sx126x_setup(sx126x_t *dev, const sx126x_params_t *params, uint8_t index);

/**
 * @brief   Initialize the given device
 *
 * @param[in,out] dev                   Device descriptor of the driver
 *
 * @return                  0 on success
 */
int sx126x_init(sx126x_t *dev);

/**
 * @brief   Converts symbol value to time in milliseconds.
 *
 * @param[in] dev                      Device descriptor of the driver
 * @param[in] symbols                  Symbols
 *
 * @return Time for symbol(s) in milliseconds
 */
int sx126x_symbol_to_msec(sx126x_t *dev, uint16_t symbols);

/**
 * @brief   Gets the channel RF frequency.
 *
 * @param[in]  dev                     Device descriptor of the driver
 *
 * @return The channel frequency
 */
uint32_t sx126x_get_channel(const sx126x_t *dev);

/**
 * @brief   Sets the channel RF frequency.
 *
 * @param[in] dev                      Device descriptor of the driver
 * @param[in] freq                     Channel RF frequency
 */
void sx126x_set_channel(sx126x_t *dev, uint32_t freq);

/**
 * @brief   Gets the LoRa bandwidth
 *
 * @param[in] dev                      Device descriptor of the driver
 *
 * @return the bandwidth
 */
uint8_t sx126x_get_bandwidth(const sx126x_t *dev);

/**
 * @brief   Checks if a LoRa bandwidth is supported by the device
 *
 * @param[in] dev        Device descriptor of the driver
 * @param[in] bandwidth  The bandwidth, LORA_BW_*
 *
 * @return true if the bandwidth is supported
 */
bool sx126x_bandwidth_is_supported(const sx126x_t *dev, lora_bw_t bandwidth);

/**
 * @brief   Sets the LoRa bandwidth
 *
 * @param[in] dev                      Device descriptor of the driver
 * @param[in] bandwidth                The new bandwidth
 */
void sx126x_set_bandwidth(sx126x_t *dev, uint8_t bandwidth);

/**
 * @brief   Gets the LoRa spreading factor
 *
 * @param[in] dev                      Device descriptor of the driver
 *
 * @return the spreading factor
 */
uint8_t sx126x_get_spreading_factor(const sx126x_t *dev);

/**
 * @brief   Sets the LoRa spreading factor
 *
 * @param[in] dev                      Device descriptor of the driver
 * @param[in] sf                       The spreading factor
 */
void sx126x_set_spreading_factor(sx126x_t *dev, uint8_t sf);

/**
 * @brief   Gets the LoRa coding rate
 *
 * @param[in] dev                      Device descriptor of the driver
 *
 * @return the current LoRa coding rate
 */
uint8_t sx126x_get_coding_rate(const sx126x_t *dev);

/**
 * @brief   Sets the LoRa coding rate
 *
 * @param[in] dev                      Device descriptor of the driver
 * @param[in] cr                       The LoRa coding rate
 */
void sx126x_set_coding_rate(sx126x_t *dev, uint8_t cr);

/**
 * @brief   Sets the TX power and ramp time
 *
 * The actual transmission power may be different depending on device capabilities and board design.
 *
 * @param[in] dev                       Device descriptor of the driver
 * @param[in] power_dbm                 The TX power in dBm
 * @param[in] ramp_time                 The ramp time
 *
 * @retval 0 on success
 * @retval -EINVAL on error
 */
int sx126x_set_tx_power(sx126x_t *dev, int8_t power_dbm, sx126x_ramp_time_t ramp_time);

/**
 * @brief   Gets the payload length
 *
 * @param[in] dev                      Device descriptor of the driver
 *
 * @return the payload length
 */
uint8_t sx126x_get_lora_payload_length(const sx126x_t *dev);

/**
 * @brief   Sets the payload length
 *
 * @param[in] dev                      Device descriptor of the driver
 * @param[in] len                      The payload len
 */
void sx126x_set_lora_payload_length(sx126x_t *dev, uint8_t len);

/**
 * @brief   Checks if CRC verification mode is enabled
 *
 * @param[in] dev                      Device descriptor of the driver
 *
 * @return the LoRa single mode
 */
bool sx126x_get_lora_crc(const sx126x_t *dev);

/**
 * @brief   Enable/Disable CRC verification mode
 *
 * @param[in] dev                      Device descriptor of the driver
 * @param[in] crc                      The CRC check mode
 */
void sx126x_set_lora_crc(sx126x_t *dev, bool crc);

/**
 * @brief   Gets the LoRa implicit header mode
 *
 * @param[in] dev                      Device descriptor of the driver
 *
 * @return the LoRa implicit mode
 */
bool sx126x_get_lora_implicit_header(const sx126x_t *dev);

/**
 * @brief   Sets LoRa implicit header mode
 *
 * @param[in] dev                      Device descriptor of the driver
 * @param[in] mode                     The header mode
 */
void sx126x_set_lora_implicit_header(sx126x_t *dev, bool mode);

/**
 * @brief   Gets the LoRa preamble length
 *
 * @param[in] dev                      Device descriptor of the driver
 *
 * @return the preamble length
 */
uint16_t sx126x_get_lora_preamble_length(const sx126x_t *dev);

/**
 * @brief   Sets the LoRa preamble length
 *
 * @param[in] dev                      Device descriptor of the driver
 * @param[in] preamble                 The LoRa preamble length
 */
void sx126x_set_lora_preamble_length(sx126x_t *dev, uint16_t preamble);

/**
 * @brief   Checks if the LoRa inverted IQ mode is enabled/disabled
 *
 * @param[in] dev                      Device descriptor of the driver
 *
 * @return the LoRa IQ inverted mode
 */
bool sx126x_get_lora_iq_invert(const sx126x_t *dev);

/**
 * @brief   Enable/disable the LoRa IQ inverted mode
 *
 * @param[in] dev                      Device descriptor of the driver
 * @param[in] iq_invert                The LoRa IQ inverted mode
 */
void sx126x_set_lora_iq_invert(sx126x_t *dev, bool iq_invert);

/** @brief  Get the PA configuration for a given TX power
 *
 * @param[in] dev                       Device descriptor of the driver
 * @param[in] tx_power_dbm              Transmission power in dBm
 *
 * @return the PA configuration
 * @retval NULL if no configuration is feasible for the given TX power
 */
const sx126x_pa_cfg_params_t *sx126x_get_default_pa_cfg(sx126x_t *dev, int8_t tx_power_dbm);

#ifdef __cplusplus
}
#endif

/** @} */
