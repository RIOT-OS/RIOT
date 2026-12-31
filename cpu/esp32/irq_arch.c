/*
 * SPDX-FileCopyrightText: 2022 Gunar Schorcht
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_esp32
 * @{
 *
 * @file
 * @brief       Implementation of the kernels irq interface
 *
 * @author      Gunar Schorcht <gunar@schorcht.net>
 *
 * @}
 */

#include <inttypes.h>

#include "irq_arch.h"
#include "log.h"
#include "periph_cpu.h"

#include "esp_attr.h"
#include "esp_bit_defs.h"
#include "esp_cpu.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "rom/ets_sys.h"
#include "soc/interrupts.h"
#include "soc/periph_defs.h"
#include "soc/soc.h"
#include "esp_intr_alloc.h"

#define ENABLE_DEBUG 0
#include "debug.h"

#ifndef ETS_CAN_INTR_SOURCE
#define ETS_CAN_INTR_SOURCE     ETS_TWAI_INTR_SOURCE
#endif

typedef struct intr_handle_data_t {
    int     src;   /* peripheral interrupt source */
    uint8_t intr;  /* interrupt number */
    uint8_t level;
} intr_handle_data_t;

/* TODO change to a clearer and more dynamic approach */
static const struct intr_handle_data_t _irq_data_table[] = {
#ifndef __XTENSA__
    { ETS_FROM_CPU_INTR0_SOURCE, CPU_INUM_SOFTWARE, 1 },
#endif
    { ETS_TG0_WDT_LEVEL_INTR_SOURCE, CPU_INUM_WDT, 1 },
    { ETS_TG0_T0_LEVEL_INTR_SOURCE, CPU_INUM_RTT, 1 },
#if TIMER_GROUP_TIMERS_NUMOF > 1
    { ETS_TG0_T1_LEVEL_INTR_SOURCE, CPU_INUM_TIMER, 2 },
#endif
#if TIMER_GROUP_NUMOF > 1
    { ETS_TG1_T0_LEVEL_INTR_SOURCE, CPU_INUM_TIMER, 2 },
#  if TIMER_GROUP_TIMERS_NUMOF > 1
    { ETS_TG1_T1_LEVEL_INTR_SOURCE, CPU_INUM_TIMER, 2 },
#  endif /* TIMER_GROUP_TIMERS_NUMOF > 1 */
#endif /* TIMER_GROUP_NUMOF > 1 */
#if CPU_FAM_ESP32
    { ETS_TG0_LACT_LEVEL_INTR_SOURCE, CPU_INUM_SYSTIMER, 2 },
#elif CPU_FAM_ESP32S2
    /* ESP-IDF v6.x uses the system timer for esp_timer on ESP32-S2 */
    { ETS_SYSTIMER_TARGET2_INTR_SOURCE, CPU_INUM_SYSTIMER, 1 },
#elif CPU_FAM_ESP32S3 || \
      CPU_FAM_ESP32C3 || CPU_FAM_ESP32C6 || CPU_FAM_ESP32H2
    { ETS_SYSTIMER_TARGET2_INTR_SOURCE, CPU_INUM_SYSTIMER, 2 },
#else
#  error "Platform implementation is missing"
#endif
    { ETS_UART0_INTR_SOURCE, CPU_INUM_UART, 1 },
    { ETS_UART1_INTR_SOURCE, CPU_INUM_UART, 1 },
#if SOC_UART_HP_NUM > 2
    { ETS_UART2_INTR_SOURCE, CPU_INUM_UART, 1 },
#endif
    { ETS_GPIO_INTR_SOURCE, CPU_INUM_GPIO, 1 },
    { ETS_I2C_EXT0_INTR_SOURCE, CPU_INUM_I2C, 1 },
#if SOC_HP_I2C_NUM > 1
    { ETS_I2C_EXT1_INTR_SOURCE, CPU_INUM_I2C, 1 },
#endif
#if SOC_BLE_SUPPORTED
#  if CPU_FAM_ESP32 || CPU_FAM_ESP32S3 || CPU_FAM_ESP32C3
    { ETS_RWBLE_INTR_SOURCE, CPU_INUM_BLE, 1 },
#  elif CPU_FAM_ESP32C6
    { ETS_LP_TIMER_INTR_SOURCE, CPU_INUM_BLE, 1 },
    { ETS_BT_MAC_INTR_SOURCE, CPU_INUM_BT_MAC, 1 },
#  elif CPU_FAM_ESP32H2
    { ETS_LP_BLE_TIMER_INTR_SOURCE, CPU_INUM_BLE, 1 },
    { ETS_BT_MAC_INTR_SOURCE, CPU_INUM_BT_MAC, 1 },
#  else
#    error "Platform implementation is missing"
#  endif
#endif /* SOC_BLE_SUPPORTED */
#if SOC_EMAC_SUPPORTED
    { ETS_ETH_MAC_INTR_SOURCE, CPU_INUM_ETH, 1 },
#endif
#if SOC_IEEE802154_SUPPORTED
#  if CPU_FAM_ESP32C6
    { ETS_ZB_MAC_SOURCE, CPU_INUM_ZMAC, 3},
#  elif CPU_FAM_ESP32H2
    { ETS_ZB_MAC_INTR_SOURCE, CPU_INUM_ZMAC, 3},
#  else
#    error "Platform implementation is missing"
#  endif
#endif
#if SOC_RMT_SUPPORTED
    { ETS_RMT_INTR_SOURCE, CPU_INUM_RMT, 1 },
#endif
#if SOC_SDMMC_HOST_SUPPORTED
    { ETS_SDIO_HOST_INTR_SOURCE, CPU_INUM_SDMMC, 2 },
#endif
#if SOC_TWAI_SUPPORTED
#  if CPU_FAM_ESP32 || CPU_FAM_ESP32S3 || \
      CPU_FAM_ESP32S2 || CPU_FAM_ESP32C3
    { ETS_TWAI_INTR_SOURCE, CPU_INUM_CAN, 1 },
#  elif CPU_FAM_ESP32C6 || CPU_FAM_ESP32H2
    { ETS_TWAI0_INTR_SOURCE, CPU_INUM_CAN, 1 },
#  else
#    error "Platform implementation is missing"
#  endif
#endif /* SOC_TWAI_SUPPORTED */
#if SOC_USB_OTG_SUPPORTED
    { ETS_USB_INTR_SOURCE, CPU_INUM_USB, 1 },
#endif
#if SOC_USB_SERIAL_JTAG_SUPPORTED
    { ETS_USB_SERIAL_JTAG_INTR_SOURCE, CPU_INUM_SERIAL_JTAG, 1 },
#endif
#if SOC_LCDCAM_I80_LCD_SUPPORTED
    { ETS_LCD_CAM_INTR_SOURCE, CPU_INUM_LCDCAM, 2 },
#endif
#if defined(MODULE_ESP_LCD) && (CPU_FAM_ESP32 || CPU_FAM_ESP32S2)
    /* ESP32 and ESP32-S2 use the I2S peripheral for the LCD i80 bus */
    { ETS_I2S0_INTR_SOURCE, CPU_INUM_LCDCAM, 2 },
#  if CPU_FAM_ESP32
    { ETS_I2S1_INTR_SOURCE, CPU_INUM_LCDCAM, 2 },
#  endif
#endif
};

#define IRQ_DATA_TABLE_SIZE        ARRAY_SIZE(_irq_data_table)

void esp_irq_init(void)
{
#ifdef SOC_CPU_HAS_FLEXIBLE_INTC
    /* to avoid to do it in every component, we initialize levels here once */
    for (unsigned i = 0; i < IRQ_DATA_TABLE_SIZE; i++) {
        esp_cpu_intr_set_priority(_irq_data_table[i].intr, _irq_data_table[i].level);
    }
#endif
}

void esp_intr_enable_source(int inum)
{
    esp_cpu_intr_enable(BIT(inum));
}

void esp_intr_disable_source(int inum)
{
    esp_cpu_intr_disable(BIT(inum));
}

esp_err_t esp_intr_enable(intr_handle_t handle)
{
    assert(handle != NULL);
    esp_intr_enable_source(handle->intr);
    return ESP_OK;
}

esp_err_t esp_intr_disable(intr_handle_t handle)
{
    assert(handle != NULL);
    esp_intr_disable_source(handle->intr);
    return ESP_OK;
}

/**
 * @brief Emulates the according ESP-IDF function
 *
 * This function provides a compatible interface to the ESP-IDF function for
 * source code compatibility. In difference to ESP-IDF it uses a fix interrupt
 * assignment scheme based on a very limited number of peripheral interrupt
 * signals.
 *
 * TODO free allocation scheme as in ESP-IDF
 */
esp_err_t esp_intr_alloc(int source, int flags, intr_handler_t handler,
                         void *arg, intr_handle_t *ret_handle)
{
    DEBUG("%s source=%d flags=0x%04"PRIx16" handler=%p arg=%p\n",
          __func__, source, (uint16_t)flags, handler, arg);
    unsigned i;
    for (i = 0; i < IRQ_DATA_TABLE_SIZE; i++) {
        if (_irq_data_table[i].src == source) {
            break;
        }
    }

    if (i == IRQ_DATA_TABLE_SIZE) {
        LOG_ERROR("%s source=%d not found in interrupt allocation table\n",
                  __func__, source);
        return ESP_ERR_NOT_FOUND;
    }

    /* route the interrupt source to the CPU interrupt */
    intr_matrix_set(PRO_CPU_NUM, _irq_data_table[i].src, _irq_data_table[i].intr);

    /* set the interrupt handler */
    esp_cpu_intr_set_handler(_irq_data_table[i].intr, handler, arg);

#ifdef SOC_CPU_HAS_FLEXIBLE_INTC
    int level = esp_intr_flags_to_level(flags);
    /* use the default level if flags don't specify one */
    esp_cpu_intr_set_priority(_irq_data_table[i].intr,
                              level ? level : _irq_data_table[i].level);
    esp_cpu_intr_set_type(_irq_data_table[i].intr,
                          flags & ESP_INTR_FLAG_EDGE ? ESP_CPU_INTR_TYPE_EDGE
                                                     : ESP_CPU_INTR_TYPE_LEVEL);
#endif

#if SOC_INT_PLIC_SUPPORTED
    RV_CLEAR_CSR(mideleg, BIT(_irq_data_table[i].intr));
#endif

    /* enable the interrupt if ESP_INTR_FLAG_INTRDISABLED is not set */
    if ((flags & ESP_INTR_FLAG_INTRDISABLED) == 0) {
        esp_cpu_intr_enable(BIT(_irq_data_table[i].intr));
    }
    else {
        esp_cpu_intr_disable(BIT(_irq_data_table[i].intr));
    }

    if (ret_handle) {
        *((intr_handle_t *)ret_handle) = (const intr_handle_t)&_irq_data_table[i];
    }

    DEBUG("%s source=%d routed to interrupt %u\n",
          __func__, source, _irq_data_table[i].intr);

    return ESP_OK;
}

esp_err_t esp_intr_alloc_intrstatus(int source, int flags,
                                    uint32_t reg, uint32_t mask,
                                    intr_handler_t handler,
                                    void *arg, intr_handle_t *ret_handle)
{
    /* TODO status register and status mask handling for shared interrupts */
    (void)reg;
    (void)mask;
    return esp_intr_alloc(source, flags, handler, arg, ret_handle);
}

esp_err_t esp_intr_alloc_info(const esp_intr_alloc_info_t *info,
                              intr_handle_t *ret_handle)
{
    assert(info);
    /* TODO status register and status mask handling for shared interrupts,
     * binding to another interrupt given by `bind_by` is not supported */
    return esp_intr_alloc(info->source, info->flags, info->handler, info->arg,
                          ret_handle);
}

esp_err_t esp_intr_free(intr_handle_t handle)
{
    return esp_intr_disable(handle);
}

int esp_intr_get_cpu(intr_handle_t handle)
{
    return PRO_CPU_NUM;
}

static volatile uint32_t esp_intr_noniram_state;
static uint32_t esp_intr_noniram_call_counter = 0;

void IRAM_ATTR esp_intr_noniram_disable(void)
{
    if (esp_intr_noniram_call_counter == 0) {
        esp_intr_noniram_state = irq_disable();
    }
    esp_intr_noniram_call_counter++;
}

void IRAM_ATTR esp_intr_noniram_enable(void)
{
    if (esp_intr_noniram_call_counter) {
        esp_intr_noniram_call_counter--;
        if (esp_intr_noniram_call_counter == 0) {
            irq_restore(esp_intr_noniram_state);
        }
    };
}
