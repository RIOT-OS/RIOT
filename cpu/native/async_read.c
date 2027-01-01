/*
 * SPDX-FileCopyrightText: 2015 Ludwig Knüpfer <ludwig.knuepfer@fu-berlin.de>,
 * SPDX-FileCopyrightText: 2015 Martine Lenders <mlenders@inf.fu-berlin.de>
 * SPDX-FileCopyrightText: 2015 Kaspar Schleiser <kaspar@schleiser.de>
 * SPDX-FileCopyrightText: 2015 Ell-i open source co-operative
 * SPDX-FileCopyrightText: 2015 Takuo Yonezawa <Yonezawa-T2@mail.dnp.co.jp>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @brief   Multiple asynchronous read on file descriptors
 * @ingroup cpu_native
 * @author  Takuo Yonezawa <Yonezawa-T2@mail.dnp.co.jp>
 */

#include <err.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/select.h>

#include "async_read.h"
#include "native_internal.h"

static int _next_index;
static struct pollfd _fds[ASYNC_READ_NUMOF];
static async_read_t pollers[ASYNC_READ_NUMOF];

static void _sigio_child(int fd);

#ifdef __APPLE__
/* poll() of macOS doesn't support devices like terminals. This also applies to
 * current versions, see its man page:
 * https://github.com/apple-oss-distributions/xnu/blob/rel/xnu-12377/bsd/man/man2/poll.2#L211-L212
 */
static int _poll(struct pollfd *fds, int numof, int timeout)
{
    fd_set readable;
    int max = -1;
    struct timeval tv = {
        .tv_sec = timeout / 1000,
        .tv_usec = (timeout % 1000) * 1000,
    };

    FD_ZERO(&readable);
    for (int i = 0; i < numof; i++) {
        FD_SET(fds[i].fd, &readable);
        if (fds[i].fd > max) {
            max = fds[i].fd;
        }
    }

    int res = real_select(max + 1, &readable, NULL, NULL, (timeout < 0) ? NULL : &tv);
    for (int i = 0; i < numof; i++) {
        fds[i].revents = ((res > 0) && FD_ISSET(fds[i].fd, &readable)) ? POLLIN : 0;
    }
    return res;
}
#else
#  define _poll real_poll
#endif

static void _async_io_isr(void) {
    if (_poll(_fds, _next_index, 0) > 0) {
        for (int i = 0; i < _next_index; i++) {
            /* handle if one of the events has happened */
            if (_fds[i].revents & _fds[i].events) {
                pollers[i].cb(_fds[i].fd, pollers[i].arg);
            }
        }
    }
}

void native_async_read_setup(void) {
    native_register_interrupt(SIGIO, _async_io_isr);
}

void native_async_read_cleanup(void) {
    native_unregister_interrupt(SIGIO);

    for (int i = 0; i < _next_index; i++) {
        /* don't close stdin */
        if (_fds[i].fd != STDIN_FILENO) {
            real_close(_fds[i].fd);
        }
        if (pollers[i].child_pid) {
            kill(pollers[i].child_pid, SIGKILL);
        }
    }
}

void native_async_read_continue(int fd) {
    for (int i = 0; i < _next_index; i++) {
        if (_fds[i].fd == fd && pollers[i].child_pid) {
            kill(pollers[i].child_pid, SIGCONT);
        }
    }
}

static void _add_handler(int fd, void *arg, native_async_read_callback_t handler) {
    _fds[_next_index].fd = fd;
    _fds[_next_index].events = POLLIN | POLLPRI;
    async_read_t *poll = &pollers[_next_index];

    poll->child_pid = 0;
    poll->cb = handler;
    poll->arg = arg;
    poll->fd = &_fds[_next_index];
}

void native_async_read_add_handler(int fd, void *arg, native_async_read_callback_t handler) {
    if (_next_index >= ASYNC_READ_NUMOF) {
        err(EXIT_FAILURE, "native_async_read_add_handler(): too many callbacks");
    }

    _add_handler(fd, arg, handler);

    /* configure fds to send signals on io */
    if (real_fcntl(fd, F_SETOWN, _native_pid) == -1) {
        err(EXIT_FAILURE, "native_async_read_add_handler(): fcntl(F_SETOWN)");
    }
    /* set file access mode to non-blocking */
    if (real_fcntl(fd, F_SETFL, O_NONBLOCK | O_ASYNC) == -1) {
        err(EXIT_FAILURE, "native_async_read_add_handler(): fcntl(F_SETFL)");
    }

    _next_index++;
}

void native_async_read_remove_handler(int fd)
{
    int res = real_fcntl(fd, F_GETFL);
    if (res < 0) {
        err(EXIT_FAILURE, "native_async_read_remove_handler(): fcntl(F_GETFL)");
    }
    unsigned flags = (unsigned)res & ~O_ASYNC;
    res = real_fcntl(fd, F_SETFL, flags);
    if (res < 0) {
        err(EXIT_FAILURE, "native_async_read_remove_handler(): fcntl(F_SETFL)");
    }

    unsigned i;
    for (i = 0; (i < (unsigned)_next_index) && (_fds[i].fd != fd); i++) { };
    if (i == (unsigned)_next_index) {
        return;
    }

    native_unregister_interrupt(SIGIO);
    for (; i < (unsigned)_next_index - 1; i++) {
        _fds[i] = _fds[i + 1];
    }
    _next_index--;
    native_register_interrupt(SIGIO, _async_io_isr);

    _fds[_next_index] = (struct pollfd){ 0 };
}

void native_async_read_add_int_handler(int fd, void *arg, native_async_read_callback_t handler) {
    if (_next_index >= ASYNC_READ_NUMOF) {
        err(EXIT_FAILURE, "native_async_read_add_int_handler(): too many callbacks");
    }

    _add_handler(fd, arg, handler);

    _sigio_child(_next_index);
    _next_index++;
}

static void _sigio_child(int index)
{
    struct pollfd fds = _fds[index];
    async_read_t *poll = &pollers[_next_index];
    pid_t parent = _native_pid;
    pid_t child;
    if ((child = real_fork()) == -1) {
        err(EXIT_FAILURE, "sigio_child: fork");
    }
    if (child > 0) {
        poll->child_pid = child;

        /* return in parent process */
        return;
    }

    sigset_t sigmask;

    sigemptyset(&sigmask);
    sigaddset(&sigmask, SIGCONT);
    sigprocmask(SIG_BLOCK, &sigmask, NULL);

    /* watch tap interface and signal parent process if data is
     * available */
    while (1) {
        if (_poll(&fds, 1, -1) == 1) {
            kill(parent, SIGIO);
        }
        else {
            kill(parent, SIGKILL);
            err(EXIT_FAILURE, "osx_sigio_child: select");
        }

        /* If SIGCONT is sent before calling pause(), the process stops
         * forever, so using sigwait instead. */

        int sig;

        sigemptyset(&sigmask);
        sigaddset(&sigmask, SIGCONT);
        sigwait(&sigmask, &sig);
    }
}
