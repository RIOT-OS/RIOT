/*
 * SPDX-FileCopyrightText: 2025 Gunar Schorcht
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_esp32
 * @ingroup     config
 * @brief       Compile-time configuration macros for ESP32-C6 SoCs
 * @{
 *
 * @file
 * @brief       ESP32-C6 specific compile-time configuration
 *
 * @author      Gunar Schorcht <gunar@schorcht.net>
 */

#ifndef ESP_ISR_STACKSIZE
/** Stack size used in interrupt context */
#  define ESP_ISR_STACKSIZE     (THREAD_STACKSIZE_DEFAULT)
#endif /* ESP_ISR_STACKSIZE */

/** Number of DRAM sections that can be used as heap. */
#define NUM_HEAPS (1)

#if defined(MODULE_ESP_WIFI_ANY) && defined(MODULE_ESP_IEEE802154)
#  ifndef CONFIG_GNRC_NETIF_PKTQ_MAX_BUSY_RETRIES
/**
 * @brief   Maximum number of retries of a queued packet when the medium is busy
 *
 * If Wi-Fi and IEEE 802.15.4 are used at the same time, they share the radio
 * by time division, so that transmissions over IEEE 802.15.4 often fail with
 * channel access failure while Wi-Fi uses the radio. Since the medium is
 * usually busy only for a short time in this case, retrying such packets from
 * the packet queue noticeably reduces packet loss.
 */
#    define CONFIG_GNRC_NETIF_PKTQ_MAX_BUSY_RETRIES   (3U)
#  endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
}
#endif

/** @} */
