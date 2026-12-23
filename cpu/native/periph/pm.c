/*
 * SPDX-FileCopyrightText: 2016 Kaspar Schleiser <kaspar@schleiser.de>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @ingroup cpu_native
 * @ingroup drivers_periph_pm
 * @brief   Native Power Management implementation
 * @author  Kaspar Schleiser <kaspar@schleiser.de>
 */

#include <err.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

#include "irq.h"
#include "periph/pm.h"
#include "native_internal.h"
#include "async_read.h"
#include "tty_uart.h"

#ifdef MODULE_PERIPH_SPIDEV_LINUX
#include "spidev_linux.h"
#endif
#ifdef MODULE_PERIPH_GPIO_LINUX
#include "gpiodev_linux.h"
#endif

#define ENABLE_DEBUG 0
#include "debug.h"

unsigned _native_retval = EXIT_SUCCESS;

static void _native_sleep(void)
{
    sigset_t all, prev;

    _native_pending_syscalls_up(); /* no switching here */

    /* A signal may already have been accepted, but not handled yet:
     * native_signal_action() only records signals that arrive while
     * _native_in_isr is set (e.g. at the end of an ISR, after the last check
     * for pending signals) or while _native_pending_syscalls is set (e.g.
     * just before we go to sleep here). Check for those with all signals
     * blocked, and let sigsuspend() unblock and wait atomically, so no
     * signal can be recorded between the check and the wait. */
    sigfillset(&all);
    if (pthread_sigmask(SIG_SETMASK, &all, &prev) != 0) {
        errx(EXIT_FAILURE, "_native_sleep: pthread_sigmask");
    }
    if (!native_irq_is_pending()) {
        sigsuspend(&prev);
    }
    if (pthread_sigmask(SIG_SETMASK, &prev, NULL) != 0) {
        errx(EXIT_FAILURE, "_native_sleep: pthread_sigmask");
    }

    _native_pending_syscalls_down();

    if (native_irq_is_pending()) {
        _native_pending_syscalls_up();
        _native_syscall_leave();
    }
}

#if !defined(MODULE_PM_LAYERED)
void pm_set_lowest(void)
{
    _native_sleep();
}
#endif

void pm_set(unsigned mode)
{
    if (mode == 0) {
        _native_sleep();
    }
}

void pm_off(void)
{
    puts("\nnative: exiting");
#ifdef MODULE_PERIPH_SPIDEV_LINUX
    spidev_linux_teardown();
#endif
#ifdef MODULE_PERIPH_GPIO_LINUX
    gpio_linux_teardown();
#endif
#ifdef MODULE_VFS_DEFAULT
    extern void auto_unmount_vfs(void);
    auto_unmount_vfs();
#endif
    real_exit(_native_retval);
}

void pm_reboot(void)
{
    printf("\n\n\t\t!! REBOOT !!\n\n");

    native_async_read_cleanup();
#ifdef MODULE_PERIPH_SPIDEV_LINUX
    spidev_linux_teardown();
#endif
#ifdef MODULE_PERIPH_GPIO_LINUX
    gpio_linux_teardown();
#endif
#ifdef MODULE_VFS_DEFAULT
    extern void auto_unmount_vfs(void);
    auto_unmount_vfs();
#endif

    if ((real_execve(_native_argv[0], _native_argv, NULL) == -1) && (errno != ENOTSUP)) {
        err(EXIT_FAILURE, "reboot: execve");
    }

    /* Before version 10.6, Mac OS X refuses execve() in processes with multiple
     * threads. Do it in a child, which only has one, and stay around as its
     * parent process. */
    irq_disable();
    pid_t child = real_fork();
    if (child == -1) {
        err(EXIT_FAILURE, "reboot: fork");
    }
    if (child != 0) {
        int status;
        while ((waitpid(child, &status, 0) == -1) && (errno == EINTR)) {}
        real_exit(WIFEXITED(status) ? WEXITSTATUS(status) : EXIT_FAILURE);
    }

    if (real_execve(_native_argv[0], _native_argv, NULL) == -1) {
        err(EXIT_FAILURE, "reboot: execve");
    }

    errx(EXIT_FAILURE, "reboot: this should not have been reached");
}
