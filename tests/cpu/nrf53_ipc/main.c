/*
 * SPDX-FileCopyrightText: 2026 Inria
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     tests
 * @{
 *
 * @file
 * @brief       Application core of the nrf53_ipc test: messages of all
 *              sizes to the network core, which sends them back reversed
 *
 * @author      Alexandre Abadie <alexandre.abadie@inria.fr>
 *
 * @}
 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>

#include "nrf53_ipc.h"
#include "random.h"
#include "thread.h"
#include "thread_flags.h"
#include "ztimer.h"

#define FLAG_RX         (0x1)
#define MSG_LEN_MAX     (1500U)
#define TIMEOUT_US      (100000U)
#define BENCH_COUNT     (1000U)

static thread_t *_main;
static uint8_t _tx[MSG_LEN_MAX];
static uint8_t _rx[MSG_LEN_MAX];

static void _rx_cb(void *arg)
{
    (void)arg;
    thread_flags_set(_main, FLAG_RX);
}

/* the echo of the last message, false on timeout */
static ssize_t _wait_echo(void)
{
    uint32_t start = ztimer_now(ZTIMER_USEC);

    while (ztimer_now(ZTIMER_USEC) - start < TIMEOUT_US) {
        ssize_t len = nrf53_ipc_recv(_rx, sizeof(_rx));
        if (len != 0) {
            return len;
        }
        thread_flags_wait_any(FLAG_RX);
    }
    return -ETIMEDOUT;
}

static int _echo(size_t len)
{
    for (size_t i = 0; i < len; i++) {
        _tx[i] = random_uint32();
    }
    int res = nrf53_ipc_send(_tx, len);
    if (res) {
        printf("send of %u bytes: %d\n", (unsigned)len, res);
        return res;
    }
    ssize_t rx_len = _wait_echo();
    if (rx_len != (ssize_t)len) {
        printf("echo of %u bytes: %d\n", (unsigned)len, (int)rx_len);
        return -1;
    }
    for (size_t i = 0; i < len; i++) {
        if (_rx[i] != _tx[len - 1 - i]) {
            printf("echo of %u bytes: byte %u differs\n", (unsigned)len, (unsigned)i);
            return -1;
        }
    }
    return 0;
}

int main(void)
{
    _main = thread_get_active();
    puts("nrf53_ipc test, application core");
    nrf53_ipc_init(_rx_cb, NULL);

    uint32_t start = ztimer_now(ZTIMER_USEC);
    while (!nrf53_ipc_peer_ready()) {
        if (ztimer_now(ZTIMER_USEC) - start > 1000000U) {
            puts("the network core does not answer: is netcore flashed?");
            puts("FAILURE");
            return 1;
        }
        ztimer_sleep(ZTIMER_USEC, 1000);
    }
    printf("network core ready after %u us\n", (unsigned)(ztimer_now(ZTIMER_USEC) - start));

    /* every size, the rings wrap many times */
    for (size_t len = 1; len <= MSG_LEN_MAX; len++) {
        if (_echo(len)) {
            puts("FAILURE");
            return 1;
        }
    }
    puts("echo of 1 to 1500 bytes: OK");

    for (size_t len = 4; len <= 1024; len *= 4) {
        start = ztimer_now(ZTIMER_USEC);
        for (unsigned i = 0; i < BENCH_COUNT; i++) {
            if (_echo(len)) {
                puts("FAILURE");
                return 1;
            }
        }
        uint32_t us = ztimer_now(ZTIMER_USEC) - start;
        printf("round trip of %4u bytes: %u us\n", (unsigned)len, (unsigned)(us / BENCH_COUNT));
    }
    puts("SUCCESS");
    return 0;
}
