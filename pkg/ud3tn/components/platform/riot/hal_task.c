/* 
 * SPDX-FileCopyrightText: 2026 HAW Hamburg
 * SPDX-License-Identifier: BSD-3-Clause OR Apache-2.0
 *
 * Based on ud3tn's example implementation in [ud3tn]/components/platform/posix/hal_task.c
 */
/*
 * hal_task.c
 *
 * Description: contains the RIOT implementation of the hardware
 * abstraction layer interface for thread-related functionality
 *
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "irq.h"
#include "mutex.h"
#include "platform/hal_io.h"
#include "platform/hal_task.h"
#include "platform/hal_time.h"
#include "platform/hal_types.h"
#include "thread.h"
#include "ud3tn/common.h"
#include "ud3tn/result.h"
#include "ztimer.h"

struct task_description {
    void (*task_function)(void *param);
    void *task_parameter;
};

struct task_entry {
    struct task_entry *next;
    char *stack;
    kernel_pid_t pid;
};

static struct task_entry *task_list;
static mutex_t task_list_lock = MUTEX_INIT;

static void reap_finished_tasks(void)
{
    struct task_entry **cur = &task_list;

    while (*cur != NULL) {
        struct task_entry *entry = *cur;
        unsigned state = irq_disable();
        const thread_t *t = thread_get(entry->pid);
        const bool alive = (t != NULL) && ((const char *)t >= entry->stack) &&
                           ((const char *)t < (entry->stack + THREAD_STACKSIZE_DEFAULT));
        irq_restore(state);

        if (!alive) {
            *cur = entry->next;
            free(entry->stack);
            free(entry);
        }
        else {
            cur = &entry->next;
        }
    }
}

static void *execute_riot_compat(void *task_description)
{
    struct task_description *desc = (struct task_description *)task_description;

    void (*task_function)(void *param) = desc->task_function;
    void *task_parameter = desc->task_parameter;

    free(task_description);
    task_function(task_parameter);
    return NULL;
}

enum ud3tn_result hal_task_create(void (*task_function)(void *), void *task_parameters, bool detach,
                                  TaskIdentifier_t *task_id)
{
    (void)detach;

    mutex_lock(&task_list_lock);
    reap_finished_tasks();

    struct task_description *desc = malloc(sizeof(*desc));
    struct task_entry *entry = malloc(sizeof(*entry));
    char *stack = malloc(THREAD_STACKSIZE_DEFAULT);

    if (desc == NULL || entry == NULL || stack == NULL) {
        mutex_unlock(&task_list_lock);
        UD3TN_LOG_ERROR("Allocating the task structure or stack failed!");
        free(desc);
        free(entry);
        free(stack);
        return UD3TN_FAIL;
    }

    desc->task_function = task_function;
    desc->task_parameter = task_parameters;

    kernel_pid_t pid = thread_create(stack, THREAD_STACKSIZE_DEFAULT, THREAD_PRIORITY_MAIN,
                                     THREAD_CREATE_WOUT_YIELD, execute_riot_compat, desc,
                                     "ud3tn_task");

    if (pid <= KERNEL_PID_UNDEF) {
        mutex_unlock(&task_list_lock);
        UD3TN_LOG_ERROR("Thread Creation failed!");
        free(desc);
        free(entry);
        free(stack);
        return UD3TN_FAIL;
    }

    entry->stack = stack;
    entry->pid = pid;
    entry->next = task_list;
    task_list = entry;
    mutex_unlock(&task_list_lock);

    if (task_id) {
        *task_id = (TaskIdentifier_t)(uintptr_t)pid;
    }

    return UD3TN_OK;
}

enum ud3tn_result hal_task_start_scheduler(void)
{
    while (true) {
        ztimer_sleep(ZTIMER_MSEC, 1000);
    }
    return UD3TN_OK;
}

void hal_task_delay(int delay)
{
    if (delay <= 0) {
        return;
    }
    ztimer_sleep(ZTIMER_MSEC, delay);
}
