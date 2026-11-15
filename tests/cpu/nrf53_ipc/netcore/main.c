/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Network core of the nrf53_ipc test: sends each message back,
 *              its bytes reversed
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>

#include "nrf53_ipc.h"
#include "thread.h"
#include "thread_flags.h"

#define FLAG_RX     (0x1)

static thread_t *_main;
static uint8_t _buf[NRF53_IPC_MSG_LEN_MAX];

static void _rx_cb(void *arg)
{
    (void)arg;
    thread_flags_set(_main, FLAG_RX);
}

int main(void)
{
    unsigned count = 0;

    _main = thread_get_active();
    puts("nrf53_ipc test, network core");
    nrf53_ipc_init(_rx_cb, NULL);

    while (1) {
        thread_flags_wait_any(FLAG_RX);
        ssize_t len;
        while ((len = nrf53_ipc_recv(_buf, sizeof(_buf))) > 0) {
            for (ssize_t i = 0; i < len / 2; i++) {
                uint8_t tmp = _buf[i];
                _buf[i] = _buf[len - 1 - i];
                _buf[len - 1 - i] = tmp;
            }
            while (nrf53_ipc_send(_buf, len) == -ENOSPC) {
                thread_yield();
            }
            if ((++count % 1000) == 0) {
                printf("%u messages\n", count);
            }
        }
    }
    return 0;
}
