/*
 * SPDX-FileCopyrightText: 2021 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     boards_nucleo-wl55jc
 * @{
 *
 * @file        board.c
 * @brief       Board specific implementations for the Nucleo-wl55jc board
 *
 *
 * @author      Akshai M <akshai.m@fu-berlin.de>
 *
 * @}
 */

#include <stdio.h>

#include "board.h"
#include "periph/gpio.h"

void board_init(void)
{
    if (IS_USED(MODULE_SX126X_STM32WL)) {
        /* Initialize the GPIO control for RF 3-port switch (SP3T) */
        gpio_init(FE_CTRL1, GPIO_OUT);
        gpio_init(FE_CTRL2, GPIO_OUT);
        gpio_init(FE_CTRL3, GPIO_OUT);
    }
}

/**
 * @brief Callback to set RF switch mode
 *
 * This function sets the GPIO's wired to the SP3T RF Switch. Nucleo-WL55JC
 * supports three modes of operation.
 */
#if IS_USED(MODULE_SX126X_STM32WL)
void nucleo_wl55jc_sx126x_set_rf_mode(sx126x_t *dev, sx126x_rf_mode_t rf_mode)
{
    (void)dev;
    switch (rf_mode) {
    case SX126X_RF_MODE_RX:
        gpio_set(FE_CTRL1);
        gpio_clear(FE_CTRL2);
        gpio_set(FE_CTRL3);
        break;

    case SX126X_RF_MODE_TX_LPA:
        gpio_set(FE_CTRL1);
        gpio_set(FE_CTRL2);
        gpio_set(FE_CTRL3);
        break;

    case SX126X_RF_MODE_TX_HPA:
        gpio_clear(FE_CTRL1);
        gpio_set(FE_CTRL2);
        gpio_set(FE_CTRL3);
        break;

    default:
        break;
    }
}
/**
 * @brief Callback to get PA config
 *
 * This board supports both LPA and HPA configurations.
 */
const sx126x_pa_cfg_params_t *nucleo_wl55jc_sx126x_get_pa_config(sx126x_t *dev, int8_t tx_power_dbm)
{
    if (dev->params->tx_pa_mode == SX126X_RF_MODE_TX_LPA &&
        sx126x_lpa_power_is_valid(tx_power_dbm)) {
        return sx126x_get_nominal_lpa_config();
    }
    else if (dev->params->tx_pa_mode == SX126X_RF_MODE_TX_HPA &&
             sx126x_hpa_power_is_valid(tx_power_dbm)) {
        return sx126x_get_nominal_hpa_config();
    }

    return NULL;
}

#endif
