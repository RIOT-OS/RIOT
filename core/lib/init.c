/*
 * SPDX-FileCopyrightText: 2016 Kaspar Schleiser <kaspar@schleiser.de>
 * SPDX-FileCopyrightText: 2013 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     core_internal
 * @{
 *
 * @file
 * @brief       Platform-independent kernel initialization
 *
 * @author      Kaspar Schleiser <kaspar@schleiser.de>
 *
 * @}
 */

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include "auto_init.h"
#include "irq.h"
#include "kernel_init.h"
#include "log.h"
#include "periph/pm.h"
#include "thread.h"
#include "stdio_base.h"
#include "test_utils/main_exit_cb.h"

#include "test_utils/print_stack_usage.h"

#if IS_USED(MODULE_VFS)
#  include "vfs.h"
#endif

#define ENABLE_DEBUG 0
#include "debug.h"

#ifndef CONFIG_BOOT_MSG_STRING
#  define CONFIG_BOOT_MSG_STRING "main(): This is RIOT! (Version: " \
    RIOT_VERSION ")"
#endif

extern int main(void);

static char main_stack[THREAD_STACKSIZE_MAIN];
#if IS_USED(MODULE_CORE_SMP)
#  include "sched.h"
#  include "smp.h"

/* one idle thread per core, idle_stack is the one of core 0 */
static char idle_stacks[SMP_CORE_NUMOF][THREAD_STACKSIZE_IDLE];
#  define idle_stack    (idle_stacks[0])
static const char *const idle_names[] = { "idle", "idle1", "idle2", "idle3",
                                          "idle4", "idle5", "idle6", "idle7" };
#else
static char idle_stack[THREAD_STACKSIZE_IDLE];
#endif

static void *main_trampoline(void *arg)
{
    (void)arg;

#if MODULE_VFS
    vfs_bind_stdio();
#endif

    if (IS_USED(MODULE_AUTO_INIT)) {
        auto_init();
    }

    if (!IS_ACTIVE(CONFIG_SKIP_BOOT_MSG) && !IS_USED(MODULE_STDIO_NULL)) {
        LOG_INFO(CONFIG_BOOT_MSG_STRING "\n");
    }

    int res = main();

    if (IS_USED(MODULE_TEST_UTILS_MAIN_EXIT_CB)) {
        test_utils_main_exit_cb(res);
    }

    if (IS_USED(MODULE_TEST_UTILS_PRINT_STACK_USAGE) &&
        IS_USED(MODULE_CORE_IDLE_THREAD)) {
        print_stack_usage_metric("idle", idle_stack, THREAD_STACKSIZE_IDLE);
    }

#ifdef CPU_NATIVE
    extern unsigned _native_retval;
    if (!_native_retval) {
        _native_retval = res;
    }
#endif

    if (IS_ACTIVE(CONFIG_CORE_EXIT_WITH_MAIN) && IS_USED(MODULE_PERIPH_PM)) {
        pm_off();
    }

    return NULL;
}

static void *idle_thread(void *arg)
{
    (void)arg;

    while (1) {
        if (IS_USED(MODULE_PERIPH_PM)) {
            pm_set_lowest();
        }
    }

    return NULL;
}

void kernel_init(void)
{
    if (!IS_USED(MODULE_CORE_THREAD)) {
        /* RIOT without threads */
        main_trampoline(NULL);
        while (1) {}
        return;
    }

    irq_disable();

#if IS_USED(MODULE_CORE_SMP)
    sched_cores_online = 1;

    for (unsigned core = 0; core < SMP_CORE_NUMOF; core++) {
        kernel_pid_t pid = thread_create(idle_stacks[core], sizeof(idle_stacks[core]),
                                         THREAD_PRIORITY_IDLE,
                                         THREAD_CREATE_WOUT_YIELD,
                                         idle_thread, NULL, idle_names[core]);
        sched_set_core_mask(thread_get(pid), 1U << core);
    }
#else
    if (IS_USED(MODULE_CORE_IDLE_THREAD)) {
        thread_create(idle_stack, sizeof(idle_stack),
                      THREAD_PRIORITY_IDLE,
                      THREAD_CREATE_WOUT_YIELD,
                      idle_thread, NULL, "idle");
    }
#endif

    thread_create(main_stack, sizeof(main_stack),
                  THREAD_PRIORITY_MAIN,
                  THREAD_CREATE_WOUT_YIELD,
                  main_trampoline, NULL, "main");

#if IS_USED(MODULE_CORE_SMP)
    for (unsigned core = 1; core < SMP_CORE_NUMOF; core++) {
        smp_arch_core_start(core);
    }
#endif

    cpu_switch_context_exit();
}

#if IS_USED(MODULE_CORE_SMP)
void kernel_init_secondary(unsigned core)
{
    /* waits until core 0 has started its first thread */
    irq_disable();

    sched_cores_online |= 1U << core;

    cpu_switch_context_exit();
}
#endif

void early_init(void)
{
    /* initialize leds */
    if (IS_USED(MODULE_PERIPH_INIT_LEDS)) {
        extern void led_init(void);
        led_init();
    }

    stdio_init();
}
