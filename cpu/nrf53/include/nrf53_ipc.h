/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @defgroup    cpu_nrf53_ipc nRF53 inter-core messages
 * @ingroup     cpu_nrf53
 * @brief       Messages between the application and the network cores of
 *              the nRF5340
 *
 * Both cores run RIOT with this module. The messages go through two ring
 * buffers in a block of RAM at the end of the RAM of the application core,
 * one for each direction, and the IPC peripheral signals new messages to
 * the other core.
 *
 * Each ring buffer has a single writer and a single reader: the writer only
 * moves the write index, the reader only moves the read index. A message is
 * a 16 bit length, then the payload, both copied with a wrap at the end of
 * the buffer.
 *
 * The application core initializes the shared RAM when it starts the
 * network core (module `nrf53_netcore`). Each start of the application core
 * restarts the network core, so both always begin with empty buffers.
 *
 * @{
 *
 * @file
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Size of the shared RAM, at the end of the RAM of the application
 *          core
 */
#define NRF53_IPC_SHM_LEN       (0x4000U)

/**
 * @brief   Address of the shared RAM, the same for both cores
 */
#define NRF53_IPC_SHM_ADDR      (0x20080000U - NRF53_IPC_SHM_LEN)

/**
 * @brief   Size of each ring buffer, a power of 2
 */
#define NRF53_IPC_RING_LEN      (0x1000U)

/**
 * @brief   Longest message
 */
#define NRF53_IPC_MSG_LEN_MAX   (NRF53_IPC_RING_LEN - sizeof(uint16_t))

/**
 * @brief   Callback, in interrupt context, when the other core sent messages
 *
 * Read them with @ref nrf53_ipc_recv, outside of the interrupt if they take
 * time to handle.
 */
typedef void (*nrf53_ipc_cb_t)(void *arg);

/**
 * @brief   Initialize the messages and tell the other core
 *
 * @param[in] cb    callback on new messages, may be NULL
 * @param[in] arg   argument of the callback
 */
void nrf53_ipc_init(nrf53_ipc_cb_t cb, void *arg);

/**
 * @brief   Whether the other core initialized its messages
 */
bool nrf53_ipc_peer_ready(void);

/**
 * @brief   Send a message to the other core
 *
 * Safe from threads and interrupts. Does not wait: on -ENOSPC, try again
 * once the other core read some messages.
 *
 * @param[in] data  payload
 * @param[in] len   payload length, up to @ref NRF53_IPC_MSG_LEN_MAX
 *
 * @return  0 on success
 * @return  -EMSGSIZE when the message is too long
 * @return  -ENOSPC when the ring buffer has no room for it now
 */
int nrf53_ipc_send(const void *data, size_t len);

/**
 * @brief   Send a message made of two parts, e.g. a type and a packet
 *
 * @return  same as @ref nrf53_ipc_send, for the total length
 */
int nrf53_ipc_send2(const void *head, size_t head_len,
                    const void *data, size_t len);

/**
 * @brief   Length of the next message
 *
 * @return  the length, 0 when there is none
 */
size_t nrf53_ipc_peek(void);

/**
 * @brief   Read the next message
 *
 * Only one thread reads the messages.
 *
 * @param[out] buf  buffer for the payload
 * @param[in]  len  buffer length
 *
 * @return  payload length, 0 when there is no message
 * @return  -ENOBUFS when @p buf is too short, the message stays
 */
ssize_t nrf53_ipc_recv(void *buf, size_t len);

/**
 * @brief   Drop the next message, e.g. one too long for the buffer of
 *          @ref nrf53_ipc_recv
 */
void nrf53_ipc_skip(void);

#ifdef __cplusplus
}
#endif

/** @} */
