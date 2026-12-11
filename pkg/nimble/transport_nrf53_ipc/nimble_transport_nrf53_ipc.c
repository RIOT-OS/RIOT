/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     pkg_nimble
 * @{
 *
 * @file
 * @brief       HCI transport of NimBLE between the cores of the nRF5340
 *
 * The controller runs on the network core, the host on the application
 * core. Each HCI packet is one message of @ref cpu_nrf53_ipc: its H4 packet
 * type, then the packet.
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <assert.h>
#include <errno.h>

#include "event.h"
#include "event/thread.h"
#include "macros/utils.h"
#include "mutex.h"
#include "nimble_riot.h"
#include "nrf53_ipc.h"
#include "thread.h"

#include "syscfg/syscfg.h"
#include "os/os.h"
#include "nimble/ble.h"
#include "nimble/transport.h"
#include "nimble/transport/hci_h4.h"

#define ACL_HDR_LEN     (4U)
#define CMD_HDR_LEN     (3U)
#define EVT_HDR_LEN     (2U)
/* the longest packet: a command of 255 bytes or the longest ACL data */
#define PKT_LEN_MAX     MAX(ACL_HDR_LEN + MYNEWT_VAL(BLE_TRANSPORT_ACL_SIZE), \
                            CMD_HDR_LEN + UINT8_MAX)
/* tries of a send to a full ring buffer, a yield between two */
#define SEND_TRIES      (1000U)

static struct hci_h4_sm _h4sm;
static event_t _rx_ev;

/* the message read from the ring buffer, and what the parser took of it */
static uint8_t _rx_buf[1 + PKT_LEN_MAX];
static size_t _rx_len;
static size_t _rx_pos;

/* ACL data, linearized */
static uint8_t _acl_buf[ACL_HDR_LEN + MYNEWT_VAL(BLE_TRANSPORT_ACL_SIZE)];
static mutex_t _acl_lock = MUTEX_INIT;

static int _send(uint8_t type, const void *pkt, size_t len)
{
    for (unsigned i = 0; i < SEND_TRIES; i++) {
        int res = nrf53_ipc_send2(&type, 1, pkt, len);
        if (res != -ENOSPC) {
            return (res == 0) ? 0 : BLE_ERR_MEM_CAPACITY;
        }
        thread_yield();
    }
    return BLE_ERR_MEM_CAPACITY;
}

static int _send_acl(struct os_mbuf *om)
{
    int res = BLE_ERR_MEM_CAPACITY;
    uint16_t len = OS_MBUF_PKTLEN(om);

    mutex_lock(&_acl_lock);
    if (len <= sizeof(_acl_buf) && os_mbuf_copydata(om, 0, len, _acl_buf) == 0) {
        res = _send(HCI_H4_ACL, _acl_buf, len);
    }
    mutex_unlock(&_acl_lock);
    os_mbuf_free_chain(om);
    return res;
}

static int _frame_cb(uint8_t pkt_type, void *data)
{
    switch (pkt_type) {
#if NIMBLE_CFG_CONTROLLER
    case HCI_H4_CMD:
        return ble_transport_to_ll_cmd(data);
    case HCI_H4_ACL:
        return ble_transport_to_ll_acl(data);
#else
    case HCI_H4_EVT:
        return ble_transport_to_hs_evt(data);
    case HCI_H4_ACL:
        return ble_transport_to_hs_acl(data);
#endif
    default:
        return -1;
    }
}

/* in the event thread: give the messages to the parser */
static void _rx_handler(event_t *ev)
{
    (void)ev;

    while (1) {
        if (_rx_pos == _rx_len) {
            ssize_t len = nrf53_ipc_recv(_rx_buf, sizeof(_rx_buf));
            if (len <= 0) {
                /* no message, or one longer than any HCI packet: drop it */
                if (len < 0) {
                    nrf53_ipc_skip();
                    continue;
                }
                return;
            }
            _rx_len = len;
            _rx_pos = 0;
        }
        int used = hci_h4_sm_rx(&_h4sm, &_rx_buf[_rx_pos], _rx_len - _rx_pos);
        if (used <= 0) {
            /* no buffer for the packet now: try again later */
            thread_yield();
            event_post(EVENT_PRIO_MEDIUM, &_rx_ev);
            return;
        }
        _rx_pos += used;
    }
}

static void _rx_cb(void *arg)
{
    (void)arg;
    event_post(EVENT_PRIO_MEDIUM, &_rx_ev);
}

static void _init(const struct hci_h4_allocators *allocs)
{
    _rx_ev.handler = _rx_handler;
    hci_h4_sm_init(&_h4sm, allocs, _frame_cb);
}

#if NIMBLE_CFG_CONTROLLER
int ble_transport_to_hs_evt_impl(void *buf)
{
    uint8_t *evt = buf;
    int res = _send(HCI_H4_EVT, evt, EVT_HDR_LEN + evt[1]);

    ble_transport_free(buf);
    return res;
}

int ble_transport_to_hs_acl_impl(struct os_mbuf *om)
{
    return _send_acl(om);
}

void ble_transport_hs_init(void)
{
    /* the LL is not initialized yet: nimble_riot_init() starts the
     * messages with nimble_transport_nrf53_ipc_start() once it is */
    _init(&hci_h4_allocs_from_hs);
}

void nimble_transport_nrf53_ipc_start(void)
{
    nrf53_ipc_init(_rx_cb, NULL);
}
#else
int ble_transport_to_ll_cmd_impl(void *buf)
{
    uint8_t *cmd = buf;
    int res = _send(HCI_H4_CMD, cmd, CMD_HDR_LEN + cmd[2]);

    ble_transport_free(buf);
    return res;
}

int ble_transport_to_ll_acl_impl(struct os_mbuf *om)
{
    return _send_acl(om);
}

void ble_transport_ll_init(void)
{
    _init(&hci_h4_allocs_from_ll);
    nrf53_ipc_init(_rx_cb, NULL);
}
#endif
