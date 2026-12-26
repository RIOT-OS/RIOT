/*
 * SPDX-FileCopyrightText: 2019 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @author Martine S. Lenders <m.lenders@fu-berlin.de>
 * @author Benjamin Valentin <benjamin.valentin@ml-pa.com>
 */

#include <errno.h>

#include "async_read.h"
#include "kernel_defines.h"
#include "native_internal.h"

#include "stdio_base.h"

static void _async_read_wrapper(int fd, void *arg)
{
    (void)arg;

    uint8_t buf[STDIO_RX_BUFSIZE];

    int res = real_read(fd, &buf, sizeof(buf));
    if (res > 0) {
        stdio_rx_write(buf, res);
    }

    native_async_read_continue(fd);
}

static void _init(void)
{
    native_async_read_setup();
    if (IS_USED(MODULE_STDIN)) {
        native_async_read_add_int_handler(STDIN_FILENO, NULL,
                                          _async_read_wrapper);
    }
}

static ssize_t _write(const void* buffer, size_t len)
{
    const uint8_t *data = buffer;
    size_t written = 0;

    /* A signal, e.g. of a timer, may interrupt writing to a terminal after only
     * a part of the data has been written. */
    while (written < len) {
        ssize_t res = real_write(STDOUT_FILENO, data + written, len - written);
        if (res > 0) {
            written += res;
        }
        else if ((res == 0) || (errno != EINTR)) {
            return written ? (ssize_t)written : res;
        }
    }

    return written;
}

STDIO_PROVIDER(STDIO_NATIVE, _init, NULL, _write)

/** @} */
