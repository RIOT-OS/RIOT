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
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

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

#ifdef __GCOV__
void native_gcov_exit(void)
{
    extern void __gcov_dump(void);
    _native_in_isr = 1;
    _native_interrupts_enabled = false;
    __gcov_dump();
    _exit(_native_retval);
}
#endif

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
    if (sigprocmask(SIG_SETMASK, &all, &prev) == -1) {
        err(EXIT_FAILURE, "_native_sleep: sigprocmask");
    }
    if (_native_pending_signals == 0) {
        sigsuspend(&prev);
    }
    if (sigprocmask(SIG_SETMASK, &prev, NULL) == -1) {
        err(EXIT_FAILURE, "_native_sleep: sigprocmask");
    }

    _native_pending_syscalls_down();

    if (_native_pending_signals > 0) {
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
#ifdef __GCOV__
    native_gcov_exit();
    /* unreachable - native_gcov_exit() does not return */
#else
    real_exit(_native_retval);
#endif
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

    if (real_execve(_native_argv[0], _native_argv, NULL) == -1) {
        err(EXIT_FAILURE, "reboot: execve");
    }

    errx(EXIT_FAILURE, "reboot: this should not have been reached");
}
