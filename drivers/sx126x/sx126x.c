/*
 * SPDX-FileCopyrightText: 2021 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     drivers_sx126x
 * @{
 *
 * @file
 * @brief       Device driver implementation for the SX1261/2/8 and LLCC68 LoRa radio driver
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <errno.h>
#include <inttypes.h>

#include "sx126x_netdev.h"

#include "log.h"
#include "macros/units.h"
#include "net/lora.h"
#include "periph/spi.h"
#include "timex.h"

#include "sx126x.h"
#include "sx126x_regs.h"
#include "sx126x_params.h"
#include "sx126x_internal.h"

#define ENABLE_DEBUG 0
#include "debug.h"

#ifndef CONFIG_SX126X_PKT_TYPE_DEFAULT
#define CONFIG_SX126X_PKT_TYPE_DEFAULT          (SX126X_PKT_TYPE_LORA)
#endif

#ifndef CONFIG_SX126X_CHANNEL_DEFAULT
#define CONFIG_SX126X_CHANNEL_DEFAULT           (868300000UL)   /* in Hz */
#endif

#ifndef CONFIG_SX126X_TX_POWER_DEFAULT
#define CONFIG_SX126X_TX_POWER_DEFAULT          (14U)           /* in dBm */
#endif

#ifndef CONFIG_SX126X_RAMP_TIME_DEFAULT
#define CONFIG_SX126X_RAMP_TIME_DEFAULT         (SX126X_RAMP_10_US)
#endif

#if IS_USED(MODULE_SX1268)
/* sx1268 */
const sx126x_pa_cfg_params_t sx1268_pa_cfg[] = {
    /* 10 dBm */
    {
        .pa_duty_cycle = 0x00,
        .hp_max = 0x03,
        .device_sel = 0x00,
        .pa_lut = 0x01
    },
    /* 14 dBm */
    {
        .pa_duty_cycle = 0x04,
        .hp_max = 0x06,
        .device_sel = 0x00,
        .pa_lut = 0x01
    },
    /* 17 dBm */
    {
        .pa_duty_cycle = 0x02,
        .hp_max = 0x03,
        .device_sel = 0x00,
        .pa_lut = 0x01
    },
    /* 20 dBm */
    {
        .pa_duty_cycle = 0x03,
        .hp_max = 0x05,
        .device_sel = 0x00,
        .pa_lut = 0x01
    },
    /* 22 dBm */
    {
        .pa_duty_cycle = 0x04,
        .hp_max = 0x07,
        .device_sel = 0x00,
        .pa_lut = 0x01
    },
};
#endif

#if IS_USED(MODULE_SX1261) || IS_USED(MODULE_SX126X_STM32WL)
/* sx1261 */
const sx126x_pa_cfg_params_t lpa_cfg[] = {
    /* 10 dBm */
    {
        .pa_duty_cycle = 0x01,
        .hp_max = 0x00,
        .device_sel = 0x01,
        .pa_lut = 0x01
    },
    /* 14 dBm */
    {
        .pa_duty_cycle = 0x04,
        .hp_max = 0x00,
        .device_sel = 0x01,
        .pa_lut = 0x01
    },
    /* 15 dBm */
    {
        .pa_duty_cycle = 0x06,
        .hp_max = 0x00,
        .device_sel = 0x01,
        .pa_lut = 0x01
    },
};
#endif

#if IS_USED(MODULE_SX1262) || IS_USED(MODULE_LLCC68) || IS_USED(MODULE_SX126X_STM32WL)
/* sx1262, llcc68 */
const sx126x_pa_cfg_params_t hpa_cfg[] = {
    /* 14 dBm */
    {
        .pa_duty_cycle = 0x02,
        .hp_max = 0x02,
        .device_sel = 0x00,
        .pa_lut = 0x01
    },
    /* 17 dBm */
    {
        .pa_duty_cycle = 0x02,
        .hp_max = 0x03,
        .device_sel = 0x00,
        .pa_lut = 0x01
    },
    /* 20 dBm */
    {
        .pa_duty_cycle = 0x03,
        .hp_max = 0x05,
        .device_sel = 0x00,
        .pa_lut = 0x01
    },
    /* 22 dBm */
    {
        .pa_duty_cycle = 0x04,
        .hp_max = 0x07,
        .device_sel = 0x00,
        .pa_lut = 0x01
    }
};
#endif

/* Configure PA optimal settings for maximum output power.
 * These values are defined by Semtech in the respective IC datasheet,
 * section 13.1.14 SetPaConfig.
 * and are optimal for respectively desired TX output power. */

static int8_t _select_pa_cfg(sx126x_t *dev, int8_t tx_power_dbm,
                             const sx126x_pa_cfg_params_t **pa_cfg)
{
#if IS_USED(MODULE_SX126X_STM32WL)
    if (sx126x_is_stm32wl(dev)) {
        if (tx_power_dbm <= 10) {
            *pa_cfg = &lpa_cfg[0];
            return 10;
        }
        else if (tx_power_dbm <= 14) {
#if IS_USED(MODULE_SX126X_RF_SWITCH)
            /* Only lora-e5 and nucleo-wl55jc are using this module
            I think the parameter was introduced because 14dbm can be
            achieved with both LPA and HPA settings. */
            if (dev->params->tx_pa_mode == SX126X_RF_MODE_TX_LPA) {
                *pa_cfg = &lpa_cfg[1];
            }
            else {
                *pa_cfg = &hpa_cfg[0];
            }
#else
            *pa_cfg = &hpa_cfg[0];
#endif
            return 14;
        }
        else if (tx_power_dbm <= 17) {
            *pa_cfg = &hpa_cfg[1];
            return 17;
        }
        else if (tx_power_dbm <= 20) {
            *pa_cfg = &hpa_cfg[2];
            return 20;
        }
        else {
            *pa_cfg = &hpa_cfg[3];
            return 22;
        }
    }
#endif
#if IS_USED(MODULE_SX1261)
    if (sx126x_is_sx1261(dev)) {
        if (tx_power_dbm <= 10) {
            *pa_cfg = &lpa_cfg[0];
            return 10;
        }
        else if (tx_power_dbm <= 14) {
            *pa_cfg = &lpa_cfg[1];
            return 14;
        }
        else {
            *pa_cfg = &lpa_cfg[2];
            return 15;
        }
    }
#endif
#if IS_USED(MODULE_SX1262) || IS_USED(MODULE_LLCC68)
    if (sx126x_is_sx1262(dev) || sx126x_is_llcc68(dev)) {
        if (tx_power_dbm <= 14) {
            *pa_cfg = &hpa_cfg[0];
            return 14;
        }
        else if (tx_power_dbm <= 17) {
            *pa_cfg = &hpa_cfg[1];
            return 17;
        }
        else if (tx_power_dbm <= 20) {
            *pa_cfg = &hpa_cfg[2];
            return 20;
        }
        else {
            *pa_cfg = &hpa_cfg[3];
            return 22;
        }
    }
#endif
#if IS_USED(MODULE_SX1268)
    if (sx126x_is_sx1268(dev)) {
        if (tx_power_dbm <= 10) {
            *pa_cfg = &sx1268_pa_cfg[0];
            return 10;
        }
        else if (tx_power_dbm <= 14) {
            *pa_cfg = &sx1268_pa_cfg[1];
            return 14;
        }
        else if (tx_power_dbm <= 17) {
            *pa_cfg = &sx1268_pa_cfg[2];
            return 17;
        }
        else if (tx_power_dbm <= 20) {
            *pa_cfg = &sx1268_pa_cfg[3];
            return 20;
        }
        else {
            *pa_cfg = &sx1268_pa_cfg[4];
            return 22;
        }
    }
#endif
    return -1; /* should not be return if any available driver is used */
}

void sx126x_setup(sx126x_t *dev, const sx126x_params_t *params, uint8_t index)
{
    netdev_t *netdev = &dev->netdev;

    netdev->driver = &sx126x_driver;
    dev->params = (sx126x_params_t *)params;
    netdev_register(&dev->netdev, NETDEV_SX126X, index);
}

/* Codes of the LoRa bandwidths, indexed by LORA_BW_* */
static const sx126x_lora_bw_t _bandwidths[] = {
    [LORA_BW_125_KHZ]   = SX126X_LORA_BW_125,
    [LORA_BW_250_KHZ]   = SX126X_LORA_BW_250,
    [LORA_BW_500_KHZ]   = SX126X_LORA_BW_500,
    [LORA_BW_7_8_KHZ]   = SX126X_LORA_BW_007,
    [LORA_BW_10_4_KHZ]  = SX126X_LORA_BW_010,
    [LORA_BW_15_6_KHZ]  = SX126X_LORA_BW_015,
    [LORA_BW_20_8_KHZ]  = SX126X_LORA_BW_020,
    [LORA_BW_31_25_KHZ] = SX126X_LORA_BW_031,
    [LORA_BW_41_7_KHZ]  = SX126X_LORA_BW_041,
    [LORA_BW_62_5_KHZ]  = SX126X_LORA_BW_062,
};

static inline bool _is_2g4_bandwidth(uint8_t bandwidth)
{
    return (bandwidth >= LORA_BW_200_KHZ) && (bandwidth <= LORA_BW_1600_KHZ);
}

bool sx126x_bandwidth_is_supported(const sx126x_t *dev, lora_bw_t bandwidth)
{
    /* The 2.4 GHz bandwidths, from LORA_BW_200_KHZ to LORA_BW_1600_KHZ, are not
     * supported by the SX126x */
    if ((bandwidth >= ARRAY_SIZE(_bandwidths)) || _is_2g4_bandwidth(bandwidth)) {
        return false;
    }
    /* The LLCC68 only supports the bandwidths of 125, 250 and 500 kHz */
    if (sx126x_is_llcc68(dev)) {
        return (bandwidth == LORA_BW_125_KHZ) || (bandwidth == LORA_BW_250_KHZ) ||
               (bandwidth == LORA_BW_500_KHZ);
    }
    return true;
}

int sx126x_symbol_to_msec(sx126x_t *dev, uint16_t symbols)
{
    /* Refer section 6.1.4 LoRa Time-on-Air in SX1268 datasheet */
    return ((uint64_t)symbols * (1UL << dev->mod_params.sf) * MS_PER_SEC) /
           lora_bw_to_hz(sx126x_get_bandwidth(dev));
}

static uint8_t _compute_ldro(sx126x_t *dev)
{
    /* The low data rate optimization is required when a symbol lasts at
     * least 16 ms */
    uint32_t symbol_len_ms = sx126x_symbol_to_msec(dev, 1);

    if (symbol_len_ms >= 16) {
        return 0x01;
    }

    return 0x00;
}

static void sx126x_init_default_config(sx126x_t *dev)
{
    /* packet type must be set first */
    sx126x_set_pkt_type(dev, SX126X_PKT_TYPE_LORA);
    sx126x_set_channel(dev, CONFIG_SX126X_CHANNEL_DEFAULT);
    sx126x_set_tx_power(dev,  CONFIG_SX126X_TX_POWER_DEFAULT, CONFIG_SX126X_RAMP_TIME_DEFAULT);
#ifdef CONFIG_SX126X_DEFAULT_SYNC_WORD
    sx126x_set_lora_sync_word(dev, CONFIG_SX126X_DEFAULT_SYNC_WORD);
#endif

    assert(sx126x_bandwidth_is_supported(dev, CONFIG_LORA_BW_DEFAULT));
    dev->mod_params.bw = _bandwidths[CONFIG_LORA_BW_DEFAULT];
    dev->mod_params.sf = (sx126x_lora_sf_t)CONFIG_LORA_SF_DEFAULT;
    dev->mod_params.cr = (sx126x_lora_cr_t)CONFIG_LORA_CR_DEFAULT;
    dev->mod_params.ldro = _compute_ldro(dev);
    sx126x_set_lora_mod_params(dev, &dev->mod_params);

    dev->pkt_params.pld_len_in_bytes = 0;
    dev->pkt_params.crc_is_on = !IS_ACTIVE(CONFIG_LORA_PAYLOAD_CRC_OFF_DEFAULT);
    dev->pkt_params.header_type = (
        IS_ACTIVE(CONFIG_LORA_FIXED_HEADER_LEN_MODE_DEFAULT) ? true : false
        );
    dev->pkt_params.preamble_len_in_symb = CONFIG_LORA_PREAMBLE_LENGTH_DEFAULT;
    dev->pkt_params.invert_iq_is_on = (
        IS_ACTIVE(CONFIG_LORA_IQ_INVERTED_DEFAULT) ? true : false
        );
    sx126x_set_lora_pkt_params(dev, &dev->pkt_params);
}

#if IS_ACTIVE(SX126X_SPI)
static void _dio1_isr(void *arg)
{
    netdev_trigger_event_isr(arg);
}
#endif

/**
 * @brief   Detect whether an SX126x device is actually connected
 * @param   dev     Initialized device descriptor to use
 * @pre     @p dev is initialized and the /CS pin has been configured
 *
 * This sadly is a bit more involved than one would hope, as no vendor and
 * model codes are in the register map that can be searched for. Instead,
 * we write the packet type (or rather modulation type) to be 100% the device
 * must be configured to use LoRa modulation, then read this back and expect
 * it to be LoRa. In we also check the device status to be valid, which adds
 * one more known bit to compare against.
 */
static bool _sx126x_detect(sx126x_t *dev)
{
    sx126x_pkt_type_t pkt_type = UINT8_MAX;
    sx126x_chip_status_t radio_status = { 0 };
    sx126x_set_pkt_type(dev, SX126X_PKT_TYPE_LORA);
    sx126x_get_status(dev, &radio_status);
    sx126x_get_pkt_type(dev, &pkt_type);

    if ((pkt_type == SX126X_PKT_TYPE_LORA) && (radio_status.chip_mode)) {
        return true;
    }
    DEBUG("[sx126x] pkt_type = %x, radio_status.chip_mode = %u\n",
               (unsigned)pkt_type, (unsigned)radio_status.chip_mode);
    LOG_ERROR("[sx126x] No device detected\n");
    return false;
}

int sx126x_init(sx126x_t *dev)
{
    /* Setup SPI for SX126X */
    int res = spi_init_cs(dev->params->spi, dev->params->nss_pin);

    if (res != SPI_OK) {
        DEBUG("[sx126x] error: failed to initialize SPI_%i device (code %i)\n",
              dev->params->spi, res);
        return -1;
    }

    DEBUG("[sx126x] init: SPI_%i initialized with success\n", dev->params->spi);

#if IS_ACTIVE(SX126X_SPI)
    gpio_init(dev->params->reset_pin, GPIO_OUT);
    gpio_init(dev->params->busy_pin, GPIO_IN_PD);

    /* Initialize DIOs */
    if (gpio_is_valid(dev->params->dio1_pin)) {
        res = gpio_init_int(dev->params->dio1_pin, GPIO_IN, GPIO_RISING, _dio1_isr, dev);
        if (res < 0) {
            DEBUG("[sx126x] error: failed to initialize DIO1 pin\n");
            return res;
        }
    }
    else {
        DEBUG("[sx126x] error: no DIO1 pin defined\n");
        return -EIO;
    }
#endif

    /* Reset the device */
    sx126x_reset(dev);

    if (!_sx126x_detect(dev)) {
        return -ENODEV;
    }

    if (sx126x_is_sx1262(dev)) {
        /*  Workaround for SX1262, during the chip initialization.
            Calling this function optimizes the PA clamping threshold.
            The call must be done after a Power On Reset or a wake-up from cold start */
        sx126x_cfg_tx_clamp(dev);
    }

    /* Configure the power regulator mode */
    sx126x_set_reg_mode(dev, dev->params->regulator);

    /* Initialize radio with the default parameters */
    sx126x_init_default_config(dev);

#if IS_USED(MODULE_SX126X_DIO2)
    if (dev->params->dio2_mode == SX126X_DIO2_RF_SWITCH) {
        sx126x_set_dio2_as_rf_sw_ctrl(dev, true);
    }
#endif
#if IS_USED(MODULE_SX126X_DIO3)
     if (dev->params->dio3_mode == SX126X_DIO3_TCXO) {
        sx126x_set_dio3_as_tcxo_ctrl(dev, dev->params->dio3_arg.tcxo_volt,
                                     dev->params->dio3_arg.tcxo_timeout);
        /* Once the command SetDIO3AsTCXOCtrl(...) is sent to the device,
           the register controlling the internal cap on XTA will be automatically
           changed to 0x2F (33.4 pF) to filter any spurious injection which could occur
           and be propagated to the PLL.- Verify that. */
        uint8_t trimming_capacitor_values[2] = { 0 };
        sx126x_read_register(dev, SX126X_REG_XTATRIM,
                             trimming_capacitor_values,
                             sizeof(trimming_capacitor_values));
        /* 11.3 pF + x * 0.47pF  = 33.4pF | x = 0x2f*/
        if (trimming_capacitor_values[0] != 0x2f) {
            DEBUG("[sx126x] warning: failed to set TCXO control: SX126X_REG_XTATRIM=%02x\n",
                  trimming_capacitor_values[0]);
        }
        DEBUG("[sx126x] XTA capacitor ~ %upF\n",
              (unsigned)(0.5f + (11.3f + trimming_capacitor_values[0] * 0.47f)));
        DEBUG("[sx126x] XTB capacitor ~ %upF\n",
              (unsigned)(0.5f + (11.3f + trimming_capacitor_values[1] * 0.47f)));

        /* When the 32 MHz clock is coming from a TCXO, the calibration will fail
           and the user should request a complete calibration after calling the function
           SetDIO3AsTcxoCtrl(...). */
        sx126x_cal(dev, SX126X_CAL_ALL);
    }
#endif
    /* The user can specify the use of DC-DC by using the command SetRegulatorMode(...).
       This operation must be carried out in STDBY_RC mode only.*/
    sx126x_set_reg_mode(dev, dev->params->regulator);

    /* Initialize radio with the default parameters */
    sx126x_init_default_config(dev);

    sx126x_set_standby(dev, SX126X_STANDBY_CFG_XOSC);

    sx126x_set_dio_irq_params(dev, SX126X_IRQ_MASK_ALL, SX126X_IRQ_MASK_ALL, 0, 0);

    if (IS_ACTIVE(ENABLE_DEBUG)) {
        sx126x_pkt_type_t pkt_type;
        sx126x_get_pkt_type(dev, &pkt_type);
        DEBUG("[sx126x] init radio: pkt type: %d\n", pkt_type);

        sx126x_chip_status_t radio_status;
        sx126x_get_status(dev, &radio_status);
        DEBUG("[sx126x] init: chip mode %d\n", radio_status.chip_mode);
        DEBUG("[sx126x] init: cmd status %d\n", radio_status.cmd_status);
    }

    /* Radio Rx timeout timer stopped on preamble detection */
    sx126x_stop_timer_on_preamble(dev, true);

    return res;
}

sx126x_chip_modes_t sx126x_get_state(const sx126x_t *dev)
{
    sx126x_chip_status_t radio_status;
    sx126x_get_status(dev, &radio_status);
    return radio_status.chip_mode;
}

void sx126x_set_state(sx126x_t *dev, sx126x_chip_modes_t state)
{
    switch (state) {
    case SX126X_CHIP_MODE_TX:
        sx126x_set_tx(dev, 0); /* no TX frame timeout */
        break;
    case SX126X_CHIP_MODE_RX: {
        int timeout = (sx126x_symbol_to_msec(dev, dev->rx_timeout));
        sx126x_set_rx_tx_fallback_mode(dev, SX126X_FALLBACK_STDBY_XOSC);
        if (dev->rx_continuous) {
            /* not a timeout in ms: sx126x_set_rx() rejects it */
            sx126x_set_rx_with_timeout_in_rtc_step(dev, SX126X_RX_CONTINUOUS);
        }
        else if (timeout > 0) {
            sx126x_set_rx(dev, timeout);
        }
        else {
            sx126x_set_rx(dev, SX126X_RX_SINGLE_MODE);
        }
    } break;
    case SX126X_CHIP_MODE_STBY_RC:
    case SX126X_CHIP_MODE_STBY_XOSC:
        sx126x_set_standby(dev, state);
        break;
    default:
        break;
    }
}

uint32_t sx126x_get_channel(const sx126x_t *dev)
{
    DEBUG("[sx126x]: sx126x_get_radio_status \n");
    return dev->channel;
}

/* 9.2.1 Image Calibration for Specific Frequency Bands */
static void _cal_img(sx126x_t *dev, uint32_t freq)
{
    sx126x_chip_modes_t state = sx126x_get_state(dev);
    /* don't know what to do with frequencies that don't fit in the intervals from the datasheet */
    if (freq >= MHZ(902) && freq <= MHZ(928)) {
        /* 902 - 928 MHz band and anything upper */
        sx126x_cal_img_in_mhz(dev, 902, 928);
    }
    else if (freq >= MHZ(863) && freq <= MHZ(870)) {
        /* 863 - 870 MHz band */
        sx126x_cal_img_in_mhz(dev, 863, 870);
    }
    else if (freq >= MHZ(779) && freq <= MHZ(787)) {
        /* 779 - 787 MHz band */
        sx126x_cal_img_in_mhz(dev, 779, 787);
    }
    else if (freq >= MHZ(470) && freq <= MHZ(510)) {
        /* 470 - 510 MHz band */
        sx126x_cal_img_in_mhz(dev, 470, 510);
    }
    else if (freq >= MHZ(430) && freq <= MHZ(440)) {
        /* 430 - 440 MHz band and anything lower */
        sx126x_cal_img_in_mhz(dev, 430, 440);
    }
    else {
        /* Contact your Semtech representative for the other optimal calibration settings
           outside of the given frequency bands. */
    }
    /* Image calibration sets the chip mode back to STBY_RC */
    /* When using DIO3, TCXO switches off. */
    sx126x_set_state(dev, state);
}

void sx126x_set_channel(sx126x_t *dev, uint32_t freq)
{
    DEBUG("[sx126x]: sx126x_set_channel %" PRIu32 "Hz \n", freq);
    dev->channel = freq;
    sx126x_set_rf_freq(dev, dev->channel);
    _cal_img(dev, freq);
}

uint8_t sx126x_get_bandwidth(const sx126x_t *dev)
{
    DEBUG("[sx126x]: sx126x_get_bandwidth \n");
    for (uint8_t bw = 0; bw < ARRAY_SIZE(_bandwidths); bw++) {
        if (!_is_2g4_bandwidth(bw) && (_bandwidths[bw] == dev->mod_params.bw)) {
            return bw;
        }
    }
    /* unreachable: mod_params.bw is only set from _bandwidths */
    assert(false);
    return LORA_BW_125_KHZ;
}

void sx126x_set_bandwidth(sx126x_t *dev, uint8_t bandwidth)
{
    DEBUG("[sx126x]: sx126x_set_bandwidth %02x\n", bandwidth);
    assert(sx126x_bandwidth_is_supported(dev, bandwidth));
    dev->mod_params.bw = _bandwidths[bandwidth];
    dev->mod_params.ldro = _compute_ldro(dev);
    sx126x_set_lora_mod_params(dev, &dev->mod_params);
}

uint8_t sx126x_get_spreading_factor(const sx126x_t *dev)
{
    DEBUG("[sx126x]: sx126x_get_spreading_factor \n");
    return dev->mod_params.sf;
}

void sx126x_set_spreading_factor(sx126x_t *dev, uint8_t sf)
{
    DEBUG("[sx126x]: sx126x_set_spreading_factor : %02x\n", sf);
    dev->mod_params.sf = (sx126x_lora_sf_t)sf;
    dev->mod_params.ldro = _compute_ldro(dev);
    sx126x_set_lora_mod_params(dev, &dev->mod_params);
}

uint8_t sx126x_get_coding_rate(const sx126x_t *dev)
{
    DEBUG("[sx126x]: sx126x_get_coding_rate \n");
    return dev->mod_params.cr;
}

void sx126x_set_coding_rate(sx126x_t *dev, uint8_t cr)
{
    DEBUG("[sx126x]: sx126x_set_coding_rate %01x\n", cr);
    dev->mod_params.cr = (sx126x_lora_cr_t)cr;
    sx126x_set_lora_mod_params(dev, &dev->mod_params);
}

void sx126x_set_tx_power(sx126x_t *dev, int8_t power_dbm, sx126x_ramp_time_t ramp_time)
{
    DEBUG("[sx126x]: sx126x_set_tx_power %ddBm\n", power_dbm);
    const sx126x_pa_cfg_params_t *pa_cfg;
    int8_t pow = _select_pa_cfg(dev, power_dbm, &pa_cfg);
    if (pow > 0) {
        sx126x_set_pa_cfg(dev, pa_cfg);
        sx126x_set_tx_params(dev, pow, ramp_time);
    }
}

uint8_t sx126x_get_lora_payload_length(const sx126x_t *dev)
{
    DEBUG("[sx126x]: sx126x_get_lora_payload_length \n");
    sx126x_rx_buffer_status_t rx_buffer_status;

    sx126x_get_rx_buffer_status(dev, &rx_buffer_status);
    return rx_buffer_status.pld_len_in_bytes;
}

void sx126x_set_lora_payload_length(sx126x_t *dev, uint8_t len)
{
    DEBUG("[sx126x]: sx126x_set_lora_payload_length %d\n", len);
    dev->pkt_params.pld_len_in_bytes = len;
    sx126x_set_lora_pkt_params(dev, &dev->pkt_params);
}

bool sx126x_get_lora_crc(const sx126x_t *dev)
{
    DEBUG("[sx126x]: sx126x_get_lora_crc \n");
    return dev->pkt_params.crc_is_on;
}

void sx126x_set_lora_crc(sx126x_t *dev, bool crc)
{
    DEBUG("[sx126x]: sx126x_set_lora_crc %d\n", crc);
    dev->pkt_params.crc_is_on = crc;
    sx126x_set_lora_pkt_params(dev, &dev->pkt_params);
}

bool sx126x_get_lora_implicit_header(const sx126x_t *dev)
{
    DEBUG("[sx126x]: sx126x_get_lora_implicit_header \n");
    return dev->pkt_params.header_type == SX126X_LORA_PKT_IMPLICIT;
}

void sx126x_set_lora_implicit_header(sx126x_t *dev, bool mode)
{
    DEBUG("[sx126x]: sx126x_set_lora_implicit_header %d\n", mode);
    dev->pkt_params.header_type = (mode ? SX126X_LORA_PKT_IMPLICIT : SX126X_LORA_PKT_EXPLICIT);
    sx126x_set_lora_pkt_params(dev, &dev->pkt_params);
}

uint16_t sx126x_get_lora_preamble_length(const sx126x_t *dev)
{
    DEBUG("[sx126x]: sx126x_get_lora_preamble_length \n");
    return dev->pkt_params.preamble_len_in_symb;
}

void sx126x_set_lora_preamble_length(sx126x_t *dev, uint16_t preamble)
{
    DEBUG("[sx126x]: sx126x_set_lora_preamble_length %" PRIu16 "\n", preamble);
    dev->pkt_params.preamble_len_in_symb = preamble;
    sx126x_set_lora_pkt_params(dev, &dev->pkt_params);
}

bool sx126x_get_lora_iq_invert(const sx126x_t *dev)
{
    DEBUG("[sx126x]: sx126x_get_lora_iq_invert \n");
    return dev->pkt_params.invert_iq_is_on;
}

void sx126x_set_lora_iq_invert(sx126x_t *dev, bool iq_invert)
{
    DEBUG("[sx126x]: sx126x_set_lora_iq_invert %d\n", iq_invert);
    dev->pkt_params.invert_iq_is_on = iq_invert;
    sx126x_set_lora_pkt_params(dev, &dev->pkt_params);
}
