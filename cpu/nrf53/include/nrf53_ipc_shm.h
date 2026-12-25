/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     cpu_nrf53_ipc
 * @{
 *
 * @file
 * @brief       Layout of the RAM shared by the cores of the nRF5340, internal
 *              to @ref cpu_nrf53_ipc
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include <stdint.h>

#include "nrf53_ipc.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Value of nrf53_ipc_shm_t::magic once the application core
 *          initialized the shared RAM
 */
#define NRF53_IPC_MAGIC             (0x52494f54U)

/**
 * @name    IPC channels
 * @{
 */
#define NRF53_IPC_CHANNEL_TO_NET    (0U)    /**< new messages for the network core */
#define NRF53_IPC_CHANNEL_TO_APP    (1U)    /**< new messages for the application core */
/** @} */

/**
 * @brief   A ring buffer, one writer and one reader
 *
 * The indices run freely, the position in the buffer is the index modulo
 * its length.
 */
typedef struct {
    volatile uint32_t wr;               /**< write index, moved by the writer */
    volatile uint32_t rd;               /**< read index, moved by the reader */
    uint8_t buf[NRF53_IPC_RING_LEN];    /**< messages */
} nrf53_ipc_ring_t;

/**
 * @brief   The shared RAM
 */
typedef struct {
    volatile uint32_t magic;            /**< @ref NRF53_IPC_MAGIC once initialized */
    volatile uint32_t app_ready;        /**< the application core runs nrf53_ipc */
    volatile uint32_t net_ready;        /**< the network core runs nrf53_ipc */
    nrf53_ipc_ring_t to_net;            /**< from the application core */
    nrf53_ipc_ring_t to_app;            /**< from the network core */
} nrf53_ipc_shm_t;

/**
 * @brief   Initialize the shared RAM, by the application core while the
 *          network core is off
 */
static inline void nrf53_ipc_shm_init(void)
{
    nrf53_ipc_shm_t *shm = (nrf53_ipc_shm_t *)NRF53_IPC_SHM_ADDR;

    shm->magic = 0;
    shm->app_ready = 0;
    shm->net_ready = 0;
    shm->to_net.wr = 0;
    shm->to_net.rd = 0;
    shm->to_app.wr = 0;
    shm->to_app.rd = 0;
    __DMB();
    shm->magic = NRF53_IPC_MAGIC;
    __DMB();
}

#ifdef __cplusplus
}
#endif

/** @} */
