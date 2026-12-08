/*
 * SPDX-FileCopyrightText: 2019 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     sys
 * @{
 *
 * @file
 * @brief       STDIO over NimBLE implementation
 *
 *
 * @author      Hendrik van Essen <hendrik.ve@fu-berlin.de>
 * @author      Francisco Molina <francois-xavier.molina@inria.fr>
 *
 * @}
 */

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cond.h"
#include "irq.h"
#include "macros/utils.h"
#include "mutex.h"
#include "thread.h"

#include "nimble_riot.h"
#include "nimble/nimble_port.h"
#include "net/bluetil/ad.h"

#include "host/ble_hs.h"
#include "host/util/util.h"
#include "host/ble_gatt.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#if IS_USED(MODULE_STDIO_NIMBLE_DEBUG)
#  include "stdio_uart.h"
#  include "periph/uart.h"
#endif

#include "stdio_base.h"
#include "stdio_nimble.h"

#define NIMBLE_MAX_PAYLOAD  MYNEWT_VAL(BLE_LL_MAX_PKT_SIZE)

enum {
    STDIO_NIMBLE_DISCONNECTED,
    STDIO_NIMBLE_CONNECTED,
    STDIO_NIMBLE_SUBSCRIBED,
    STDIO_NIMBLE_SENDING,
};

/* tsrb for stdout */
static uint8_t _tsrb_stdout_mem[CONFIG_STDIO_NIMBLE_STDOUT_BUFSIZE];
static tsrb_t _tsrb_stdout = TSRB_INIT(_tsrb_stdout_mem);

/* intermediate buffer to transfer data between tsrb and nimble functions,
 * which are all based on os_mbuf implementation */
static uint8_t _stdin_read_buf[NIMBLE_MAX_PAYLOAD];
static uint8_t _stdout_write_buf[NIMBLE_MAX_PAYLOAD];

/* information about bluetooth connection */
static uint16_t _conn_handle = BLE_HS_CONN_HANDLE_NONE;
static uint16_t _val_handle_stdout;
/* only written by the NimBLE host thread */
static volatile uint8_t _status = STDIO_NIMBLE_DISCONNECTED;

/* nimble related structs */
static struct ble_gap_event_listener _gap_event_listener;

/* Both are handled by the NimBLE host thread, so _send_stdout() never runs in
 * interrupt context and never concurrently to the GAP event callback. */
static struct ble_npl_event _send_stdout_ev;
static struct ble_npl_callout _send_stdout_callout;

/* writers wait here for free space in the stdout buffer */
static mutex_t _space_lock = MUTEX_INIT;
static cond_t _space_cond = COND_INIT;

/* NimBLE host thread, must never wait for free space */
static kernel_pid_t _host_pid = KERNEL_PID_UNDEF;

#if IS_USED(MODULE_STDIO_NIMBLE_DEBUG)
/* The console itself is mirrored to stdio_uart by stdio_dispatch. The events
 * of stdio_nimble must bypass stdio, they would be sent via BLE otherwise and
 * cause new events. Only called from the NimBLE host thread. */
static void _debug_printf(const char *fmt, ...)
{
    static char buf[64];
    va_list args;

    va_start(args, fmt);
    int len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);

    if (len > 0) {
        uart_write(STDIO_UART_DEV, (const uint8_t *)buf, MIN((size_t)len, sizeof(buf) - 1));
    }
}
#else
#  define _debug_printf(...) (void)0
#endif /* IS_USED(MODULE_STDIO_NIMBLE_DEBUG) */

/**
 * @brief UUID for stdio service (value: e6d54866-0292-4779-b8f8-c52bbec91e71)
 */
static const ble_uuid128_t gatt_svr_svc_stdio_uuid
    = BLE_UUID128_INIT(0x71, 0x1e, 0xc9, 0xbe, 0x2b, 0xc5, 0xf8, 0xb8,
                       0x79, 0x47, 0x92, 0x02, 0x66, 0x48, 0xd5, 0xe6);

/**
 * @brief UUID for stdout characteristic (value: 35f28386-3070-4f3b-ba38-27507e991762)
 */
static const ble_uuid128_t gatt_svr_chr_stdout_uuid
    = BLE_UUID128_INIT(0x62, 0x17, 0x99, 0x7e, 0x50, 0x27, 0x38, 0xba,
                       0x3b, 0x4f, 0x70, 0x30, 0x86, 0x83, 0xf2, 0x35);

/**
 * @brief UUID for stdin characteristic (value: ccdd113f-40d5-4d68-86ac-a728dd82f4aa)
 */
static const ble_uuid128_t gatt_svr_chr_stdin_uuid
    = BLE_UUID128_INIT(0xaa, 0xf4, 0x82, 0xdd, 0x28, 0xa7, 0xac, 0x86,
                       0x68, 0x4d, 0xd5, 0x40, 0x3f, 0x11, 0xdd, 0xcc);

/**
 * @brief Nimble access callback for stdin characteristic
 */
static int gatt_svr_chr_access_stdin(
    uint16_t conn_handle, uint16_t attr_handle,
    struct ble_gatt_access_ctxt *ctxt, void *arg);

/**
 * @brief Dummy access callback, because nimble requires one
 */
static int gatt_svr_chr_access_noop(
    uint16_t conn_handle, uint16_t attr_handle,
    struct ble_gatt_access_ctxt *ctxt, void *arg)
{

    (void)conn_handle;
    (void)attr_handle;
    (void)ctxt;
    (void)arg;

    return 0;
}

/**
 * @brief Struct to define the stdio bluetooth service with its characteristics
 */
static const struct ble_gatt_svc_def _gatt_svr_svcs[] =
{
    /*
     * access_cb defines a callback for read and write access events on
     * given characteristics
     */
    {
        /* Service: stdio */
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = (ble_uuid_t *)&gatt_svr_svc_stdio_uuid.u,
        .characteristics = (struct ble_gatt_chr_def[]) { {
            /* Characteristic: stdout */
            .uuid = (ble_uuid_t *)&gatt_svr_chr_stdout_uuid.u,
            .access_cb = gatt_svr_chr_access_noop,
            .val_handle = &_val_handle_stdout,
            .flags = BLE_GATT_CHR_F_INDICATE,
        }, {
            /* Characteristic: stdin */
            .uuid = (ble_uuid_t *)&gatt_svr_chr_stdin_uuid.u,
            .access_cb = gatt_svr_chr_access_stdin,
            .flags = BLE_GATT_CHR_F_WRITE,
        }, {
            0, /* No more characteristics in this service */
        }, }
    },
    {
        0, /* No more services */
    },
};

static void _purge_buffer(void)
{
    stdio_clear_stdin();

#if IS_USED(MODULE_SHELL)
    /* send Ctrl-C to the shell to reset the input */
    stdio_rx_write_one('\x03');
#endif

    tsrb_clear(&_tsrb_stdout);
}

/* schedule _send_stdout() in the NimBLE host thread, safe to call from any context */
static void _wake_writers(void)
{
    mutex_lock(&_space_lock);
    cond_broadcast(&_space_cond);
    mutex_unlock(&_space_lock);
}

static void _trigger_send(void)
{
    ble_npl_eventq_put(nimble_port_get_dflt_eventq(), &_send_stdout_ev);
}

/* runs in the NimBLE host thread only */
static void _send_stdout(struct ble_npl_event *ev)
{
    (void)ev;

    /* not subscribed or an indication is still waiting for its confirmation */
    if (_status != STDIO_NIMBLE_SUBSCRIBED) {
        return;
    }

    /* an indication must fit into a single ATT PDU, NimBLE truncates it otherwise */
    size_t max_len = ble_att_mtu(_conn_handle);
    if (max_len <= 3) {
        return;
    }
    max_len -= 3;
    if (max_len > sizeof(_stdout_write_buf)) {
        max_len = sizeof(_stdout_write_buf);
    }

    int to_send = tsrb_peek(&_tsrb_stdout, _stdout_write_buf, max_len);
    if (to_send <= 0) {
        return;
    }

    struct os_mbuf *om = ble_hs_mbuf_from_flat(_stdout_write_buf, to_send);
    if (om == NULL) {
        /* out of buffers, try again later */
        ble_npl_callout_reset(&_send_stdout_callout, CONFIG_STDIO_NIMBLE_RETRY_DELAY_MS);
        return;
    }

    _status = STDIO_NIMBLE_SENDING;

    /* NimBLE reports the result synchronously via BLE_GAP_EVENT_NOTIFY_TX,
     * failures are handled there */
    if (ble_gatts_indicate_custom(_conn_handle, _val_handle_stdout, om) == 0) {
        /* bytes were successfully handed over to NimBLE, so drop them from the buffer */
        tsrb_drop(&_tsrb_stdout, to_send);
        _wake_writers();
        _debug_printf("%d bytes sent successfully\n", to_send);
    }
}

static int _gap_event_cb(struct ble_gap_event *event, void *arg)
{
    (void)arg;

    /* GAP events are always dispatched by the NimBLE host thread */
    _host_pid = thread_getpid();

    switch (event->type) {

    case BLE_GAP_EVENT_CONNECT:
        _debug_printf("BLE_GAP_EVENT_CONNECT handle: %d\n", event->connect.conn_handle);
        if (event->connect.status == 0 && _conn_handle == BLE_HS_CONN_HANDLE_NONE) {
            _status = STDIO_NIMBLE_CONNECTED;
            if (CONFIG_STDIO_NIMBLE_CLEAR_BUFFER_ON_CONNECT) {
                _purge_buffer();
            }
        }
        else if (event->connect.conn_handle == _conn_handle) {
            _conn_handle = BLE_HS_CONN_HANDLE_NONE;
            _status = STDIO_NIMBLE_DISCONNECTED;
        }
        break;

    case BLE_GAP_EVENT_DISCONNECT:
        _debug_printf("BLE_GAP_EVENT_DISCONNECT %d\n", event->disconnect.conn.conn_handle);
        if (event->disconnect.conn.conn_handle == _conn_handle) {
            _status = STDIO_NIMBLE_DISCONNECTED;
            _conn_handle = BLE_HS_CONN_HANDLE_NONE;
            ble_npl_callout_stop(&_send_stdout_callout);
            _wake_writers();
        }
        break;

    case BLE_GAP_EVENT_SUBSCRIBE:
        _debug_printf("BLE_GAP_EVENT_SUBSCRIBE %d\n", event->subscribe.conn_handle);
        if (event->subscribe.attr_handle == _val_handle_stdout) {
            if (event->subscribe.cur_indicate == 1) {
                _status = STDIO_NIMBLE_SUBSCRIBED;
                _conn_handle = event->subscribe.conn_handle;
                /* This event is emitted while NimBLE processes the CCCD write,
                 * i.e. before the write response is sent. Going through the
                 * event queue defers sending the buffered data until after
                 * the response (plus an optional grace period). */
                ble_npl_callout_reset(&_send_stdout_callout,
                                      CONFIG_STDIO_NIMBLE_SUBSCRIBE_DELAY_MS);
            }
            else {
                _status = STDIO_NIMBLE_CONNECTED;
                _conn_handle = BLE_HS_CONN_HANDLE_NONE;
                ble_npl_callout_stop(&_send_stdout_callout);
                _wake_writers();
            }
        }
        break;

    case BLE_GAP_EVENT_NOTIFY_TX:
        _debug_printf("BLE_GAP_EVENT_NOTIFY_TX %d: status %d\n", event->notify_tx.conn_handle,
                      event->notify_tx.status);
        if (event->notify_tx.indication == 1 && (event->notify_tx.conn_handle == _conn_handle)) {
            /* 0: indication was sent, wait for the confirmation
             * BLE_HS_EDONE: confirmation received, send the next chunk
             * anything else: indication failed or timed out, retry later */
            if (event->notify_tx.status == BLE_HS_EDONE) {
                _status = STDIO_NIMBLE_SUBSCRIBED;
                _trigger_send();
            }
            else if (event->notify_tx.status != 0) {
                _status = STDIO_NIMBLE_SUBSCRIBED;
                ble_npl_callout_reset(&_send_stdout_callout,
                                      CONFIG_STDIO_NIMBLE_RETRY_DELAY_MS);
            }
        }
        break;

    case BLE_GAP_EVENT_MTU:
        _debug_printf("BLE_GAP_EVENT_MTU: mtu = %d\n", event->mtu.value);
        break;
    }

    return 0;
}

static int gatt_svr_chr_access_stdin(
    uint16_t conn_handle, uint16_t attr_handle,
    struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)conn_handle;
    (void)attr_handle;
    (void)arg;

    uint16_t om_len = OS_MBUF_PKTLEN(ctxt->om);

    /* read sent data */
    int rc = ble_hs_mbuf_to_flat(ctxt->om, _stdin_read_buf, sizeof(_stdin_read_buf), &om_len);

    stdio_rx_write(_stdin_read_buf, om_len);

    return rc;
}

static void _init(void)
{
    ble_npl_event_init(&_send_stdout_ev, _send_stdout, NULL);
    ble_npl_callout_init(&_send_stdout_callout, nimble_port_get_dflt_eventq(),
                         _send_stdout, NULL);
}

static ssize_t _write(const void *buffer, size_t len)
{
    const uint8_t *data = buffer;
    size_t done = tsrb_add(&_tsrb_stdout, data, len);

    /* While an indication is in flight (STDIO_NIMBLE_SENDING), its
     * confirmation triggers the next transmission. Posting only when
     * subscribed also ensures that the NimBLE event queue is initialized. */
    if (_status == STDIO_NIMBLE_SUBSCRIBED) {
        _trigger_send();
    }

    /* Wait for free space while a client is subscribed, it is either sent
     * eventually or the connection breaks down. Without a client, the buffer
     * keeps its content and the rest is dropped, so that output never blocks
     * forever. Interrupts and the NimBLE host thread itself can't wait. */
    if (done < len && !irq_is_in() && irq_is_enabled()
            && thread_getpid() != _host_pid) {
        mutex_lock(&_space_lock);
        while (done < len) {
            /* The caller's buffer may be shared with other threads while
             * this thread sleeps, e.g. the one byte buffer of an unbuffered
             * stdout that is not locked (as on ESP32x). Wait with a copy. */
            uint8_t chunk[16];
            size_t chunk_len = MIN(len - done, sizeof(chunk));
            size_t added = 0;
            memcpy(chunk, data + done, chunk_len);

            while (1) {
                /* retry under the lock, so that no wake-up is missed */
                added += tsrb_add(&_tsrb_stdout, chunk + added, chunk_len - added);
                if (added == chunk_len || (_status != STDIO_NIMBLE_SUBSCRIBED
                                           && _status != STDIO_NIMBLE_SENDING)) {
                    break;
                }
                if (_status == STDIO_NIMBLE_SUBSCRIBED) {
                    _trigger_send();
                }
                cond_wait(&_space_cond, &_space_lock);
            }

            done += added;
            if (added < chunk_len) {
                /* the client is gone, drop the rest */
                break;
            }
        }
        mutex_unlock(&_space_lock);
    }

    /* Always report everything as written: whatever did not fit has been
     * dropped deliberately, a short count would make the libc retry in a
     * busy loop. */
    return len;
}

/* is going to be called by auto_init */
void stdio_nimble_init(void)
{
    int rc = 0;

    /* verify and add our custom services */
    rc = ble_gatts_count_cfg(_gatt_svr_svcs);
    assert(rc == 0);
    rc = ble_gatts_add_svcs(_gatt_svr_svcs);
    assert(rc == 0);

    /* reload the GATT server to link our added services */
    ble_gatts_start();

    /* register gap event listener */
    rc = ble_gap_event_listener_register(&_gap_event_listener, _gap_event_cb, NULL);
    assert(rc == 0);

    /* fix compilation error when using DEVELHELP=0 */
    (void)rc;
}

STDIO_PROVIDER(STDIO_NIMBLE, _init, NULL, _write)
