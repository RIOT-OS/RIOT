/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_nrf53_ipc
 * @{
 *
 * @file
 * @brief       Messages between the cores of the nRF5340
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <assert.h>
#include <errno.h>
#include <string.h>

#include "cpu.h"
#include "irq.h"
#include "nrf53_ipc.h"
#include "nrf53_ipc_shm.h"

#ifdef CPU_MODEL_NRF5340_NET
#  define IPC           NRF_IPC_NS
#  define TX_CHANNEL    NRF53_IPC_CHANNEL_TO_APP
#  define RX_CHANNEL    NRF53_IPC_CHANNEL_TO_NET
#  define TX_RING       (&SHM->to_app)
#  define RX_RING       (&SHM->to_net)
#  define READY         (SHM->net_ready)
#  define PEER_READY    (SHM->app_ready)
#else
#  define IPC           NRF_IPC_S
#  define TX_CHANNEL    NRF53_IPC_CHANNEL_TO_NET
#  define RX_CHANNEL    NRF53_IPC_CHANNEL_TO_APP
#  define TX_RING       (&SHM->to_net)
#  define RX_RING       (&SHM->to_app)
#  define READY         (SHM->app_ready)
#  define PEER_READY    (SHM->net_ready)
#endif

#define SHM             ((nrf53_ipc_shm_t *)NRF53_IPC_SHM_ADDR)
#define RING_MASK       (NRF53_IPC_RING_LEN - 1)

static_assert((NRF53_IPC_RING_LEN & RING_MASK) == 0, "the ring length is a power of 2");
static_assert(sizeof(nrf53_ipc_shm_t) <= NRF53_IPC_SHM_LEN, "the rings fit in the shared RAM");

static nrf53_ipc_cb_t _cb;
static void *_arg;

/* copy into the ring from index pos, with the wrap */
static void _ring_write(nrf53_ipc_ring_t *ring, uint32_t pos, const void *data, size_t len)
{
    uint32_t start = pos & RING_MASK;
    size_t first = NRF53_IPC_RING_LEN - start;

    if (first > len) {
        first = len;
    }
    memcpy(&ring->buf[start], data, first);
    memcpy(&ring->buf[0], (const uint8_t *)data + first, len - first);
}

/* copy out of the ring from index pos, with the wrap */
static void _ring_read(const nrf53_ipc_ring_t *ring, uint32_t pos, void *buf, size_t len)
{
    uint32_t start = pos & RING_MASK;
    size_t first = NRF53_IPC_RING_LEN - start;

    if (first > len) {
        first = len;
    }
    memcpy(buf, &ring->buf[start], first);
    memcpy((uint8_t *)buf + first, &ring->buf[0], len - first);
}

void nrf53_ipc_init(nrf53_ipc_cb_t cb, void *arg)
{
    assert(SHM->magic == NRF53_IPC_MAGIC);

    _cb = cb;
    _arg = arg;

    IPC->SEND_CNF[TX_CHANNEL] = 1UL << TX_CHANNEL;
    IPC->RECEIVE_CNF[RX_CHANNEL] = 1UL << RX_CHANNEL;
    IPC->INTENSET = 1UL << RX_CHANNEL;
    NVIC_EnableIRQ(IPC_IRQn);

    __DMB();
    READY = 1;
    __DMB();
    /* the IPC drops the signals sent before RECEIVE_CNF was set: messages
     * the other core wrote before then wait in the ring without a signal */
    if (RX_RING->wr != RX_RING->rd && _cb) {
        _cb(_arg);
    }
    /* wake the other core up, it may wait for this core */
    IPC->TASKS_SEND[TX_CHANNEL] = 1;
}

bool nrf53_ipc_peer_ready(void)
{
    return PEER_READY != 0;
}

int nrf53_ipc_send2(const void *head, size_t head_len, const void *data, size_t len)
{
    nrf53_ipc_ring_t *ring = TX_RING;
    size_t total = head_len + len;

    if (total > NRF53_IPC_MSG_LEN_MAX) {
        return -EMSGSIZE;
    }

    unsigned state = irq_disable();
    uint32_t wr = ring->wr;
    uint32_t used = wr - ring->rd;

    if (used + sizeof(uint16_t) + total > NRF53_IPC_RING_LEN) {
        irq_restore(state);
        return -ENOSPC;
    }
    uint16_t len16 = total;
    _ring_write(ring, wr, &len16, sizeof(len16));
    wr += sizeof(len16);
    if (head_len) {
        _ring_write(ring, wr, head, head_len);
        wr += head_len;
    }
    if (len) {
        _ring_write(ring, wr, data, len);
        wr += len;
    }
    /* the payload before the index that shows it */
    __DMB();
    ring->wr = wr;
    __DMB();
    IPC->TASKS_SEND[TX_CHANNEL] = 1;
    irq_restore(state);

    return 0;
}

int nrf53_ipc_send(const void *data, size_t len)
{
    return nrf53_ipc_send2(NULL, 0, data, len);
}

size_t nrf53_ipc_peek(void)
{
    const nrf53_ipc_ring_t *ring = RX_RING;
    uint32_t rd = ring->rd;

    if (ring->wr == rd) {
        return 0;
    }
    __DMB();
    uint16_t len16;
    _ring_read(ring, rd, &len16, sizeof(len16));
    return len16;
}

ssize_t nrf53_ipc_recv(void *buf, size_t len)
{
    nrf53_ipc_ring_t *ring = RX_RING;
    uint32_t rd = ring->rd;

    if (ring->wr == rd) {
        return 0;
    }
    /* the index before the payload it shows */
    __DMB();
    uint16_t len16;
    _ring_read(ring, rd, &len16, sizeof(len16));
    if (len16 > len) {
        return -ENOBUFS;
    }
    _ring_read(ring, rd + sizeof(len16), buf, len16);
    /* the payload is read before the writer may reuse its room */
    __DMB();
    ring->rd = rd + sizeof(len16) + len16;
    return len16;
}

void nrf53_ipc_skip(void)
{
    nrf53_ipc_ring_t *ring = RX_RING;
    uint32_t rd = ring->rd;

    if (ring->wr == rd) {
        return;
    }
    __DMB();
    uint16_t len16;
    _ring_read(ring, rd, &len16, sizeof(len16));
    __DMB();
    ring->rd = rd + sizeof(len16) + len16;
}

void isr_ipc(void)
{
    if (IPC->EVENTS_RECEIVE[RX_CHANNEL]) {
        IPC->EVENTS_RECEIVE[RX_CHANNEL] = 0;
        if (_cb) {
            _cb(_arg);
        }
    }
    cortexm_isr_end();
}
