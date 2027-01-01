/*
 * SPDX-FileCopyrightText: 2014-2017 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     core_sched
 * @{
 *
 * @file
 * @brief       Scheduler implementation
 *
 * @author      Kaspar Schleiser <kaspar@schleiser.de>
 * @author      René Kijewski <rene.kijewski@fu-berlin.de>
 * @author      Hauke Petersen <hauke.petersen@fu-berlin.de>
 *
 * @}
 */

#include <stdint.h>
#include <inttypes.h>

#include "assert.h"
#include "bitarithm.h"
#include "clist.h"
#include "irq.h"
#include "log.h"
#include "sched.h"
#include "thread.h"
#include "panic.h"

#ifdef MODULE_MPU_STACK_GUARD
#  include "mpu.h"
#endif

#include "test_utils/print_stack_usage.h"

#define ENABLE_DEBUG 0
#include "debug.h"

#ifdef PICOLIBC_TLS
#  include <picotls.h>
#endif

/* Needed by OpenOCD to read sched_threads */
#if defined(__APPLE__) && defined(__MACH__)
#  define FORCE_USED_SECTION __attribute__((used)) __attribute__((section( \
                                                                     "__OPENOCD,__openocd")))
#else
#  define FORCE_USED_SECTION __attribute__((used)) __attribute__((section( \
                                                                     ".openocd")))
#endif

/**
 * @brief   Symbols also used by OpenOCD, keep in sync with src/rtos/riot.c
 * @{
 */
#if IS_USED(MODULE_CORE_SMP)
/* KERNEL_PID_UNDEF is 0, so zero initialization is fine */
volatile kernel_pid_t sched_active_pid[SMP_CORE_NUMOF];
#else
volatile kernel_pid_t sched_active_pid = KERNEL_PID_UNDEF;
#endif
volatile thread_t *sched_threads[KERNEL_PID_LAST + 1];
volatile int sched_num_threads = 0;

static_assert(SCHED_PRIO_LEVELS <= 32, "SCHED_PRIO_LEVELS may at most be 32");

FORCE_USED_SECTION
const uint8_t max_threads = ARRAY_SIZE(sched_threads);

#ifdef DEVELHELP
/* OpenOCD can't determine struct offsets and additionally this member is only
 * available if compiled with DEVELHELP */
FORCE_USED_SECTION
const uint8_t _tcb_name_offset = offsetof(thread_t, name);
#endif
/** @} */

#if IS_USED(MODULE_CORE_SMP)
#  if IS_USED(MODULE_SCHED_RUNQ_CALLBACK)
#    error "sched_round_robin / sched_runq_callback is not supported with core_smp yet"
#  endif
#  if !IS_USED(MODULE_CORE_IDLE_THREAD)
#    error "core_smp requires an idle thread per core (core_idle_thread)"
#  endif

volatile thread_t *sched_active_thread[SMP_CORE_NUMOF];
volatile unsigned int sched_context_switch_request[SMP_CORE_NUMOF];
volatile uint8_t sched_cores_online;

clist_node_t sched_runqueues[SCHED_RUNQ_SETS][SCHED_PRIO_LEVELS];
static uint32_t runqueue_bitcache[SCHED_RUNQ_SETS];

/* runqueue @p prio of runqueue set @p set */
#  define _RQ(set, prio)        (&sched_runqueues[set][prio])
#  define _BITCACHE(set)        (runqueue_bitcache[set])
/* per core scheduler state */
#  define _ACTIVE(core)         (sched_active_thread[core])
#  define _ACTIVE_PID(core)     (sched_active_pid[core])
#  define _SWITCH_REQ(core)     (sched_context_switch_request[core])
#else
volatile thread_t *sched_active_thread;
volatile unsigned int sched_context_switch_request;

clist_node_t sched_runqueues[SCHED_PRIO_LEVELS];
static uint32_t runqueue_bitcache = 0;

/* Without core_smp, there is a single runqueue set and a single core. The
 * set and core arguments are ignored, so the generated code is exactly the
 * same as before multi-core support was added. */
#  define _RQ(set, prio)        (&sched_runqueues[prio])
#  define _BITCACHE(set)        (runqueue_bitcache)
#  define _ACTIVE(core)         (sched_active_thread)
#  define _ACTIVE_PID(core)     (sched_active_pid)
#  define _SWITCH_REQ(core)     (sched_context_switch_request)
#endif

#ifdef MODULE_SCHED_CB
static void (*sched_cb)(kernel_pid_t active_thread,
                        kernel_pid_t next_thread) = NULL;
#endif

/* Depending on whether the CLZ instruction is available, the order of the
 * runqueue_bitcache is reversed. When the instruction is available, it is
 * faster to determine the MSBit set. When it is not available it is faster to
 * determine the LSBit set. These functions abstract the runqueue modifications
 * and readout away, switching between the two orders depending on the CLZ
 * instruction availability
 */
static inline uint32_t _prio_bit(uint8_t priority)
{
#if defined(BITARITHM_HAS_CLZ)
    return BIT31 >> priority;
#else
    return 1UL << priority;
#endif
}

static inline void _set_runqueue_bit(unsigned set, uint8_t priority)
{
    (void)set;
    _BITCACHE(set) |= _prio_bit(priority);
}

static inline void _clear_runqueue_bit(unsigned set, uint8_t priority)
{
    (void)set;
    _BITCACHE(set) &= ~_prio_bit(priority);
}

static inline unsigned _get_prio_queue_from_runqueue(uint32_t bitcache)
{
#if defined(BITARITHM_HAS_CLZ)
    return 31 - bitarithm_msb(bitcache);
#else
    return bitarithm_lsb(bitcache);
#endif
}

/* Index of the runqueue set @p thread belongs to */
static inline unsigned _rq_set(const thread_t *thread)
{
#if IS_USED(MODULE_CORE_SMP)
    uint8_t mask = thread->core_mask;

    /* a single core: the thread is pinned to it */
    if (!(mask & (mask - 1))) {
        return bitarithm_lsb(mask);
    }
    return SCHED_RUNQ_SHARED;
#else
    (void)thread;
    return 0;
#endif
}

#if IS_USED(MODULE_CORE_SMP)
/* On equal priority, which runqueue set wins alternates per core */
static uint8_t _tie_take_shared;

/* Decide between the pinned and the shared candidate of equal priority.
 * Like thread_yield() on a single runqueue, this rotates: the thread that has
 * just been running gives way to the other one. */
static thread_t *_smp_tie(unsigned core, thread_t *active, thread_t *pinned,
                          thread_t *shared)
{
    if (active == pinned) {
        return shared;
    }
    if (active == shared) {
        return pinned;
    }
    _tie_take_shared ^= 1U << core;
    return (_tie_take_shared & (1U << core)) ? shared : pinned;
}

/* Highest priority thread in runqueue set @p set that is not running on a core
 * other than @p core. This also matters for the pinned threads: a thread that
 * was just pinned to @p core keeps running on its old core until that core
 * handles the context switch request, see sched_set_core_mask(). Its context is
 * only saved then, so it must not be resumed before. */
static thread_t *_smp_first(unsigned set, unsigned core)
{
    uint32_t bits = _BITCACHE(set);

    while (bits) {
        unsigned prio = _get_prio_queue_from_runqueue(bits);

        /* skip the (at most SMP_CORE_NUMOF - 1) threads running elsewhere */
        clist_node_t *last = _RQ(set, prio)->next;
        clist_node_t *node = last;
        do {
            node = node->next;
            thread_t *thread = container_of(node, thread_t, rq_entry);
            if ((thread->core < 0) || (thread->core == (int)core)) {
                return thread;
            }
        } while (node != last);

        bits &= ~_prio_bit(prio);
    }

    return NULL;
}

/* Pick the thread to run next on @p core: the highest priority thread pinned
 * to @p core, unless there is a thread with a higher priority in the shared
 * runqueues. See _smp_tie() for equal priorities. */
static thread_t *_smp_pick(unsigned core)
{
    thread_t *active = (thread_t *)_ACTIVE(core);
    thread_t *pinned = _smp_first(core, core);
    thread_t *shared = _smp_first(SCHED_RUNQ_SHARED, core);

    if (!pinned || !shared) {
        return pinned ? pinned : shared;
    }
    if (pinned->priority != shared->priority) {
        return (pinned->priority < shared->priority) ? pinned : shared;
    }
    return _smp_tie(core, active, pinned, shared);
}

/* Thread most recently made runnable by each core that was handed to another
 * core, see sched_switch() */
static thread_t *_dispatched_away[SMP_CORE_NUMOF];

/* Highest priority (lowest value) plus one of the threads handed to each core
 * since it last ran the scheduler, 0 if none. Until that core reschedules, it
 * counts as running a thread of that priority: otherwise, threads made runnable
 * in quick succession would all be handed to the same idle core. */
static uint8_t _dispatched_prio[SMP_CORE_NUMOF];

/* Make sure the runnable, but not running @p thread gets a core if it has a
 * higher priority than the thread running on one of the cores it may run on.
 * Prefers the core running the lowest priority thread and, among equals, the
 * calling core. The calling core is left to the caller (see sched_switch()),
 * other cores are notified. Must be called with the big kernel lock held.
 * Returns the selected core, -1 if no core runs a thread of lower priority. */
static int _smp_dispatch(thread_t *thread)
{
    unsigned self = sched_cpu_id();
    uint8_t mask = thread->core_mask & sched_cores_online;
    int target = -1;
    unsigned target_prio = 0;

    for (unsigned core = 0; core < SMP_CORE_NUMOF; core++) {
        if (!(mask & (1U << core))) {
            continue;
        }

        thread_t *active = (thread_t *)_ACTIVE(core);
        unsigned prio = active ? active->priority : SCHED_PRIO_LEVELS;

        if (_dispatched_prio[core] && (_dispatched_prio[core] - 1U < prio)) {
            prio = _dispatched_prio[core] - 1U;
        }

        if (prio <= thread->priority) {
            continue;
        }
        if ((target < 0) || (prio > target_prio)
            || ((prio == target_prio) && (core == self))) {
            target = core;
            target_prio = prio;
        }
    }

    if (target >= 0) {
        if (!_dispatched_prio[target]
            || (thread->priority < _dispatched_prio[target] - 1U)) {
            _dispatched_prio[target] = thread->priority + 1U;
        }
        if ((unsigned)target != self) {
            _SWITCH_REQ(target) = 1;
            smp_arch_core_notify(target);
        }
    }
    return target;
}
#endif

static void _unschedule(thread_t *active_thread)
{
    if (active_thread->status == STATUS_RUNNING) {
        active_thread->status = STATUS_PENDING;
    }

#if IS_ACTIVE(SCHED_TEST_STACK)
    /* All platforms align the stack to word boundaries (possible wasting one
     * word of RAM), so this access is not unaligned. Using an intermediate
     * cast to uintptr_t to silence -Wcast-align
     */
    if (*((uintptr_t *)(uintptr_t)active_thread->stack_start) !=
        (uintptr_t)active_thread->stack_start) {
        LOG_ERROR(
            "scheduler(): stack overflow detected, pid=%" PRIkernel_pid "\n",
            active_thread->pid);
        core_panic(PANIC_STACK_OVERFLOW, "STACK OVERFLOW");
    }
#endif
#ifdef MODULE_SCHED_CB
    if (sched_cb) {
        sched_cb(active_thread->pid, KERNEL_PID_UNDEF);
    }
#endif
}

thread_t *__attribute__((used)) sched_run(void)
{
    unsigned core = sched_cpu_id();
#if IS_USED(MODULE_CORE_SMP)
    thread_t *active_thread = (thread_t *)_ACTIVE(core);
#else
    /* reading it via _ACTIVE() changes the generated code on some platforms */
    thread_t *active_thread = thread_get_active();
#endif
    thread_t *previous_thread = active_thread;

    (void)core;

    if (!IS_USED(MODULE_CORE_IDLE_THREAD) && !_BITCACHE(0)) {
        if (active_thread) {
            _unschedule(active_thread);
            active_thread = NULL;
        }

        do {
            sched_arch_idle();
        } while (!_BITCACHE(0));
    }

    _SWITCH_REQ(core) = 0;

#if IS_USED(MODULE_CORE_SMP)
    assert(smp_bkl_is_held());
    _dispatched_away[core] = NULL;
    _dispatched_prio[core] = 0;
    thread_t *next_thread = _smp_pick(core);
    assert(next_thread);
#else
    unsigned nextrq = _get_prio_queue_from_runqueue(_BITCACHE(0));
    thread_t *next_thread = container_of(_RQ(0, nextrq)->next->next,
                                         thread_t, rq_entry);

#  if (IS_USED(MODULE_SCHED_RUNQ_CALLBACK))
    sched_runq_callback(nextrq);
#  endif
#endif

    DEBUG(
        "sched_run: active thread: %" PRIkernel_pid ", next thread: %" PRIkernel_pid "\n",
        (kernel_pid_t)((active_thread == NULL)
                       ? KERNEL_PID_UNDEF
                       : active_thread->pid),
        next_thread->pid);

    next_thread->status = STATUS_RUNNING;

    if (previous_thread == next_thread) {
#ifdef MODULE_SCHED_CB
        /* Call the sched callback again only if the active thread is NULL. When
         * active_thread is NULL, there was a sleep in between descheduling the
         * previous thread and scheduling the new thread. Call the callback here
         * again ensures that the time sleeping doesn't count as running the
         * previous thread
         */
        if (sched_cb && !active_thread) {
            sched_cb(KERNEL_PID_UNDEF, next_thread->pid);
        }
#endif
        DEBUG("sched_run: done, sched_active_thread was not changed.\n");
    }
    else {
        if (active_thread) {
            _unschedule(active_thread);
        }

#if IS_USED(MODULE_CORE_SMP)
        if (active_thread) {
            active_thread->core = -1;
        }
        next_thread->core = core;
#endif

        _ACTIVE_PID(core) = next_thread->pid;
        _ACTIVE(core) = next_thread;

#if IS_USED(MODULE_CORE_SMP)
        /* the preempted thread might be able to run on another core */
        if (active_thread && (active_thread->status >= STATUS_ON_RUNQUEUE)) {
            _smp_dispatch(active_thread);
        }
#endif

#ifdef MODULE_SCHED_CB
        if (sched_cb) {
            sched_cb(KERNEL_PID_UNDEF, next_thread->pid);
        }
#endif

#ifdef PICOLIBC_TLS
        _set_tls(next_thread->tls);
#endif

#ifdef MODULE_MPU_STACK_GUARD
        mpu_configure(
            2,                                              /* MPU region 2 */
            (uintptr_t)next_thread->stack_start + 31,       /* Base Address (rounded up) */
            MPU_ATTR(1, AP_RO_RO, 0, 1, 0, 1, MPU_SIZE_32B) /* Attributes and Size */
            );
#endif
        DEBUG("sched_run: done, changed sched_active_thread.\n");
    }

    return next_thread;
}

/* Note: Forcing the compiler to inline this function will reduce .text for applications
 *       not linking in sched_change_priority(), which benefits the vast majority of apps.
 */
static inline __attribute__((always_inline)) void _runqueue_push(thread_t *thread, uint8_t priority)
{
    DEBUG("sched_set_status: adding thread %" PRIkernel_pid " to runqueue %" PRIu8 ".\n",
          thread->pid, priority);
    unsigned set = _rq_set(thread);

    (void)set;
    clist_rpush(_RQ(set, priority), &(thread->rq_entry));
    _set_runqueue_bit(set, priority);

    /* some thread entered a runqueue
     * if it is the active runqueue
     * inform the runqueue_change callback */
#if (IS_USED(MODULE_SCHED_RUNQ_CALLBACK))
    thread_t *active_thread = thread_get_active();
    if (active_thread && active_thread->priority == priority) {
        sched_runq_callback(priority);
    }
#endif
}

/* Note: Forcing the compiler to inline this function will reduce .text for applications
 *       not linking in sched_change_priority(), which benefits the vast majority of apps.
 */
static inline __attribute__((always_inline)) void _runqueue_pop(thread_t *thread)
{
    DEBUG("sched_set_status: removing thread %" PRIkernel_pid " from runqueue %" PRIu8 ".\n",
          thread->pid, thread->priority);
    unsigned set = _rq_set(thread);

    (void)set;
    clist_remove(_RQ(set, thread->priority), &thread->rq_entry);

    if (!_RQ(set, thread->priority)->next) {
        _clear_runqueue_bit(set, thread->priority);
#if (IS_USED(MODULE_SCHED_RUNQ_CALLBACK))
        sched_runq_callback(thread->priority);
#endif
    }
}

void sched_set_status(thread_t *process, thread_status_t status)
{
#if IS_USED(MODULE_CORE_SMP)
    /* all scheduler state is protected by the big kernel lock */
    assert(smp_bkl_is_held());
#endif
    if (status >= STATUS_ON_RUNQUEUE) {
        if (!(process->status >= STATUS_ON_RUNQUEUE)) {
            _runqueue_push(process, process->priority);
#if IS_USED(MODULE_CORE_SMP)
            process->status = status;
            int target = _smp_dispatch(process);
            /* remember it for sched_switch(), which is usually called next */
            _dispatched_away[sched_cpu_id()] =
                ((target >= 0) && ((unsigned)target != sched_cpu_id()))
                ? process : NULL;
#endif
        }
    }
    else {
        if (process->status >= STATUS_ON_RUNQUEUE) {
            _runqueue_pop(process);
        }
    }

    process->status = status;
}

void sched_switch(uint16_t other_prio)
{
    thread_t *active_thread = thread_get_active();
    uint16_t current_prio = active_thread->priority;
    int on_runqueue = (active_thread->status >= STATUS_ON_RUNQUEUE);

    DEBUG("sched_switch: active pid=%" PRIkernel_pid " prio=%" PRIu16 " on_runqueue=%i "
          ", other_prio=%" PRIu16 "\n",
          active_thread->pid, current_prio, on_runqueue,
          other_prio);

#if IS_USED(MODULE_CORE_SMP)
    unsigned self = sched_cpu_id();
    thread_t *away = _dispatched_away[self];

    _dispatched_away[self] = NULL;
    /* The thread just made runnable was handed to another core, which runs a
     * thread of even lower priority (e.g. its idle thread). Preempting the
     * active thread here as well would only make this core take it away from
     * there, while the active thread (e.g. pinned to this core) waits. */
    if (on_runqueue && away && (away->priority == other_prio)) {
        DEBUG("sched_switch: handed to another core, continuing.\n");
        return;
    }
#endif

    if (!on_runqueue || (current_prio > other_prio)) {
        if (irq_is_in()) {
            DEBUG("sched_switch: setting sched_context_switch_request.\n");
            sched_request_context_switch();
        }
        else {
            DEBUG("sched_switch: yielding immediately.\n");
            thread_yield_higher();
        }
    }
    else {
        DEBUG("sched_switch: continuing without yield.\n");
    }
}

NORETURN void sched_task_exit(void)
{
    DEBUG("sched_task_exit: ending thread %" PRIkernel_pid "...\n",
          thread_getpid());

    if (IS_USED(MODULE_TEST_UTILS_PRINT_STACK_USAGE)) {
        thread_t *me = thread_get_active();
        print_stack_usage_metric(thread_get_name(me), thread_get_stackstart(me),
                                 thread_get_stacksize(me));
    }

    (void)irq_disable();
    sched_threads[thread_getpid()] = NULL;
    sched_num_threads--;

    thread_t *me = thread_get_active();
    sched_set_status(me, STATUS_STOPPED);

#if IS_USED(MODULE_CORE_SMP)
    me->core = -1;
#endif
    _ACTIVE(sched_cpu_id()) = NULL;
    cpu_switch_context_exit();
}

#ifdef MODULE_SCHED_CB
void sched_register_cb(void (*callback)(kernel_pid_t, kernel_pid_t))
{
    sched_cb = callback;
}
#endif

void sched_change_priority(thread_t *thread, uint8_t priority)
{
    assert(thread && (priority < SCHED_PRIO_LEVELS));

    if (thread->priority == priority) {
        return;
    }

    unsigned irq_state = irq_disable();

    if (thread_is_active(thread)) {
        _runqueue_pop(thread);
        _runqueue_push(thread, priority);
    }
    thread->priority = priority;

#if IS_USED(MODULE_CORE_SMP)
    if ((thread->core >= 0) && ((unsigned)thread->core != sched_cpu_id())) {
        /* running on another core: let that core reconsider */
        _SWITCH_REQ(thread->core) = 1;
        smp_arch_core_notify(thread->core);
    }
    else if ((thread->core < 0) && thread_is_active(thread)) {
        _smp_dispatch(thread);
    }
#endif

    irq_restore(irq_state);

    thread_t *active = thread_get_active();

    if ((active == thread)
        || ((active != NULL) && (active->priority > priority) && thread_is_active(thread))
        ) {
        /* If the change in priority would result in a different decision of
         * the scheduler, we need to yield to make sure the change in priority
         * takes effect immediately. This can be due to one of the following:
         *
         * 1) The priority of the thread currently running has been reduced
         *    (higher numeric value), so that other threads now have priority
         *    over the currently running.
         * 2) The priority of a pending thread has been increased (lower numeric value) so that it
         *    now has priority over the running thread.
         */
        thread_yield_higher();
    }
}

/* for compat with POSIX's sched.h - intended to be used by external code only */
int sched_yield(void)
{
    thread_yield();
    return 0;
}

#if IS_USED(MODULE_CORE_SMP)
clist_node_t *sched_runq_of_active(uint8_t prio)
{
    unsigned core = sched_cpu_id();
    thread_t *active = (thread_t *)_ACTIVE(core);

    return _RQ(active ? _rq_set(active) : core, prio);
}

void sched_set_core_mask(thread_t *thread, uint8_t mask)
{
    assert(mask && !(mask & ~SMP_CORE_MASK_ALL));
    assert(!(mask & (mask - 1)) || (mask == SMP_CORE_MASK_ALL));

    bool on_runqueue = thread->status >= STATUS_ON_RUNQUEUE;

    if (on_runqueue) {
        _runqueue_pop(thread);
    }
    thread->core_mask = mask;
    if (on_runqueue) {
        _runqueue_push(thread, thread->priority);
    }

    /* With a single core, the mask is always 1 (and the check below lets
     * GCC warn about an out of bounds access that cannot happen) */
    if ((SMP_CORE_NUMOF > 1) && (thread->core >= 0)
        && !(mask & (1U << thread->core))) {
        /* the thread runs on a core it may no longer use */
        _SWITCH_REQ(thread->core) = 1;
        if ((unsigned)thread->core != sched_cpu_id()) {
            smp_arch_core_notify(thread->core);
        }
    }
    else if ((thread->core < 0) && on_runqueue) {
        _smp_dispatch(thread);
    }
}
#endif
