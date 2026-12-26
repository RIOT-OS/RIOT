/*
 * SPDX-FileCopyrightText: 2013 Ludwig Knüpfer <ludwig.knuepfer@fu-berlin.de>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @file
 * @brief   Native CPU irq.h implementation
 * @ingroup cpu_native
 * @author  Ludwig Knüpfer <ludwig.knuepfer@fu-berlin.de>
 */

#include <err.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

#include "container.h"
#include "irq.h"
#include "cpu.h"
#include "periph/pm.h"

#include "native_internal.h"
#include "test_utils/expect.h"

#define ENABLE_DEBUG 0
#include "debug.h"
#define DEBUG_IRQ(...) DEBUG("[native] IRQ: " __VA_ARGS__)

#if IS_USED(MODULE_CORE_SMP)
volatile bool _native_interrupts_enabled_core[SMP_CORE_NUMOF];
volatile int _native_in_isr_core[SMP_CORE_NUMOF];

/* With core_smp, this file implements the interrupt control of a single core,
 * core/smp.c builds irq_disable() and friends on top of it. */
#  define IRQ_FN(name)  irq_local_##name
#else
volatile bool _native_interrupts_enabled = false;
volatile int _native_in_isr;

#  define IRQ_FN(name)  irq_##name
#endif
__thread volatile int _native_pending_syscalls;

sigset_t _native_sig_set;
#if IS_USED(MODULE_CORE_SMP)
/* Peripheral interrupts are handled by core 0 only, just like on hardware
 * where drivers enable their interrupts on the core they run on. Interrupt
 * service routines may rely on interrupting a thread of that core, e.g. to
 * round-robin it with thread_yield(). Other cores only accept IPIs. */
static sigset_t _native_sig_set_secondary;
#endif
static sigset_t _native_sig_set_dint;
static sigset_t _native_sig_set_all;
static atomic_int _native_pending_signals; /* atomic to avoid RMW races */
static int _signal_pipe_fd[2];

static _native_callback_t _native_irq_handlers[255];

/* Signals to unblock on the calling core while interrupts are enabled */
static inline const sigset_t *_enabled_sig_set(void)
{
#if IS_USED(MODULE_CORE_SMP)
    if (smp_arch_core_id() != 0) {
        return &_native_sig_set_secondary;
    }
#endif
    return &_native_sig_set;
}

void *thread_isr_stack_pointer(void)
{
    /* interrupts are executed on the stack of the interrupted thread */
    return NULL;
}

void *thread_isr_stack_start(void)
{
    return NULL;
}

void native_print_signals(void)
{
    sigset_t p, q;
    puts("native signals:\n");

    if (sigemptyset(&p) == -1) {
        err(EXIT_FAILURE, "native_print_signals: sigemptyset");
    }

    if (sigpending(&p) == -1) {
        err(EXIT_FAILURE, "native_print_signals: sigpending");
    }

    if (pthread_sigmask(SIG_SETMASK, NULL, &q) != 0) {
        errx(EXIT_FAILURE, "native_print_signals: pthread_sigmask");
    }

    for (int i = 1; i < (NSIG); i++) {
        if (_native_irq_handlers[i] != NULL || i == SIGUSR1) {
            printf("%s: %s in active thread\n",
                   strsignal(i),
                   (sigismember(&_native_sig_set, i) ? "blocked" : "unblocked")
                  );
        }

        if (sigismember(&p, i)) {
            printf("%s: pending\n", strsignal(i));
        }

        if (sigismember(&q, i)) {
            printf("%s: blocked in this context\n", strsignal(i));
        }
    }
}

/**
 * block signals
 */
unsigned IRQ_FN(disable)(void)
{
    unsigned int prev_state;

    _native_syscall_enter();
    DEBUG_IRQ("irq_disable(): _native_in_isr == %i\n", _native_in_isr);

    if (_native_in_isr == 1) {
        DEBUG_IRQ("irq_disable + _native_in_isr\n");
    }

    if (pthread_sigmask(SIG_SETMASK, &_native_sig_set_dint, NULL) != 0) {
        errx(EXIT_FAILURE, "irq_disable: pthread_sigmask");
    }

    prev_state = _native_interrupts_enabled;
    _native_interrupts_enabled = false;

    DEBUG_IRQ("irq_disable(): return\n");
    _native_syscall_leave();

    return prev_state;
}

/**
 * unblock signals
 */
unsigned IRQ_FN(enable)(void)
{
    unsigned int prev_state;

    if (_native_in_isr == 1) {
#     ifdef DEVELHELP
        real_write(STDERR_FILENO, "irq_enable + _native_in_isr\n", 27);
#     else
        DEBUG_IRQ("irq_enable + _native_in_isr\n");
#     endif
    }

    _native_syscall_enter();
    DEBUG_IRQ("irq_enable()\n");

    /* Mark the IRQ as enabled first since pthread_sigmask could call the handler
    * before returning to userspace. */

    prev_state = _native_interrupts_enabled;
    _native_interrupts_enabled = true;

    if (pthread_sigmask(SIG_SETMASK, _enabled_sig_set(), NULL) != 0) {
        errx(EXIT_FAILURE, "irq_enable: pthread_sigmask");
    }

    _native_syscall_leave();

    if (_native_in_isr == 0 && sched_context_switch_requested()) {
        DEBUG_IRQ("irq_enable() deferred thread_yield_higher()\n");
        thread_yield_higher();
    }

    DEBUG_IRQ("irq_enable(): return\n");

    return prev_state;
}

void IRQ_FN(restore)(unsigned state)
{
    DEBUG_IRQ("irq_restore()\n");

    if (state == 1) {
        IRQ_FN(enable)();
    }
    else {
        IRQ_FN(disable)();
    }

    return;
}

bool IRQ_FN(is_enabled)(void)
{
    return _native_interrupts_enabled;
}

bool irq_is_in(void)
{
    DEBUG_IRQ("irq_is_in: %i\n", _native_in_isr);
    return _native_in_isr;
}

static int _native_pop_sig(void)
{
    int nread, nleft, i;
    int sig = 0;

    nleft = sizeof(int);
    i = 0;

    while ((nleft > 0) && ((nread = real_read(_signal_pipe_fd[0], ((uint8_t*)&sig) + i, nleft))  != -1)) {
        i += nread;
        nleft -= nread;
    }

    if (nread == -1) {
        err(EXIT_FAILURE, "_native_pop_sig: real_read");
    }

    return sig;
}

bool native_irq_is_pending(void)
{
#if IS_USED(MODULE_CORE_SMP)
    if (sched_context_switch_requested()) {
        return true;
    }
#endif
    return _native_pending_signals > 0;
}

void native_irq_pend(int sig)
{
    if (real_write(_signal_pipe_fd[1], &sig, sizeof(sig)) == -1) {
        err(EXIT_FAILURE, "native_irq_pend: real_write()");
    }
    /* only count the signal once it is in the pipe, the counter is used to
     * decide whether reading from the pipe will block */
    _native_pending_signals++;
}

static void _native_call_sig_handlers(void)
{
    DEBUG_IRQ("\n\n\t\tcall sig handlers\n\n");

    while (_native_pending_signals > 0) {
        int sig = _native_pop_sig();
        _native_pending_signals--;

        if (_native_irq_handlers[sig]) {
            DEBUG_IRQ("call sig handlers: calling interrupt handler for %i\n", sig);
            _native_irq_handlers[sig]();
        }
        else if (sig == SIGUSR1) {
            warnx("call sig handlers: ignoring SIGUSR1");
        }
        else {
            errx(EXIT_FAILURE, "XXX: no handler for signal %i\nXXX: this should not have happened!\n", sig);
        }
    }

    DEBUG_IRQ("call sig handlers: return\n");
}

void _native_isr_run(bool in_signal_handler)
{
    /* signals are already blocked within the signal handler */
    if (!in_signal_handler
        && pthread_sigmask(SIG_SETMASK, &_native_sig_set_all, NULL) != 0) {
        errx(EXIT_FAILURE, "_native_isr_run: pthread_sigmask");
    }

    _native_interrupts_enabled = false;
    _native_in_isr = 1;

#if IS_USED(MODULE_CORE_SMP)
    /* exclude code running with irq_disable() on other cores. If this
     * results in a context switch, the next thread on this core releases
     * the lock, and this thread on whatever core it resumes on. */
    bool bkl = smp_bkl_acquire();
#endif

    _native_call_sig_handlers();

    if (IS_USED(MODULE_CORE_THREAD) && sched_context_switch_requested()) {
        sched_run();
        /* returns once this thread is scheduled again, maybe on another core */
        _native_switch_to_active();
    }

    _native_in_isr = 0;
    _native_interrupts_enabled = true;

#if IS_USED(MODULE_CORE_SMP)
    smp_bkl_release(bkl);
#endif

    if (!in_signal_handler
        && pthread_sigmask(SIG_SETMASK, _enabled_sig_set(), NULL) != 0) {
        errx(EXIT_FAILURE, "_native_isr_run: pthread_sigmask");
    }
}

void native_signal_action(int sig, siginfo_t *info, void *context)
{
    (void) info; /* unused at the moment */
    int saved_errno = errno;

#if IS_USED(MODULE_CORE_SMP)
    /* An inter-processor interrupt only carries the context switch request
     * of this core, which is checked by _native_isr_run() and
     * native_irq_is_pending(). Don't put it in the signal pipe, as the pipe is
     * shared by all cores. */
    if (sig != NATIVE_SIG_IPI)
#endif
    {
        /* save the signal */
        native_irq_pend(sig);
    }

    /* Only handle the interrupt right away if it is allowed to interrupt
     * the current thread, otherwise it will be handled on irq_enable() or
     * when the pending system call returns. */
    if (!_native_interrupts_enabled || _native_in_isr != 0) {
        goto out;
    }

    if (_native_pending_syscalls != 0) {
        DEBUG_IRQ("\n\n\t\tnative_signal_action: return to syscall\n\n");
        goto out;
    }

    if (!_native_is_cpu_owner()) {
        goto out;
    }

    /* Execute the ISR on the current host thread. If this results in a
     * context switch, this blocks until the interrupted thread is scheduled
     * again. */
    _native_isr_run(true);

    /* Return from the signal handler with interrupts enabled. Update the
     * mask as the set of enabled interrupts might have changed meanwhile.
     * Don't assign the whole sigset_t: The libc type may be larger than the
     * one in the kernel's signal frame, which is followed by the FPU state. */
    sigset_t *mask = &((ucontext_t *)context)->uc_sigmask;
    const sigset_t *enabled = _enabled_sig_set();
    for (int i = 1; i < NSIG; i++) {
        if (sigismember(enabled, i)) {
            sigaddset(mask, i);
        }
        else {
            sigdelset(mask, i);
        }
    }

out:
    errno = saved_errno;
}

static void _set_signal_handler(int sig, bool add)
{
    struct sigaction sa;
    int ret;

    /* update the signal mask so irq_enable()/irq_disable() will be aware */
    if (add) {
        _native_syscall_enter();
        ret = sigdelset(&_native_sig_set, sig);
        _native_syscall_leave();
    } else {
        _native_syscall_enter();
        ret = sigaddset(&_native_sig_set, sig);
        _native_syscall_leave();
    }

    if (ret == -1) {
        err(EXIT_FAILURE, "set_signal_handler: sigdelset");
    }

    memset(&sa, 0, sizeof(sa));

    /* Disable all signals during execution of the handler. */
    sigfillset(&sa.sa_mask);

    /* restart interrupted systems call */
    sa.sa_flags = SA_RESTART;

    if (add) {
        sa.sa_flags |= SA_SIGINFO; /* sa.sa_sigaction is used */
        sa.sa_sigaction = native_signal_action;
    } else
    {
        sa.sa_handler = SIG_IGN;
    }

    _native_syscall_enter();
    if (sigaction(sig, &sa, NULL)) {
        err(EXIT_FAILURE, "set_signal_handler: sigaction");
    }
    _native_syscall_leave();
}

/* TODO: use appropriate data structure for signal handlers. */
int native_register_interrupt(int sig, _native_callback_t handler)
{
    DEBUG_IRQ("native_register_interrupt\n");

    unsigned state = irq_disable();

    _native_irq_handlers[sig] = handler;
    _set_signal_handler(sig, true);

    irq_restore(state);

    return 0;
}

int native_unregister_interrupt(int sig)
{
    /* empty signal mask */
    DEBUG_IRQ("native_unregister_interrupt\n");

    unsigned state = irq_disable();

    _set_signal_handler(sig, false);
    _native_irq_handlers[sig] = NULL;

    irq_restore(state);

    return 0;
}

static void native_shutdown(int sig, siginfo_t *info, void *context)
{
    (void)sig;
    (void)info;
    (void)context;

    pm_off();
}

void native_interrupt_init(void)
{
    /* register internal signal handler, initialize local variables
     * TODO: see native_register_interrupt */
    struct sigaction sa;
    DEBUG_IRQ("native_interrupt_init\n");

    _native_pending_signals = 0;
    memset(_native_irq_handlers, 0, sizeof(_native_irq_handlers));

    sa.sa_sigaction = native_signal_action;

    if (sigfillset(&sa.sa_mask) == -1) {
        err(EXIT_FAILURE, "native_interrupt_init: sigfillset");
    }

    sa.sa_flags = SA_RESTART | SA_SIGINFO;

    /* We want to white list authorized signals */
    if (sigfillset(&_native_sig_set) == -1) {
        err(EXIT_FAILURE, "native_interrupt_init: sigprocmask");
    }
    /* we need to disable all signals during our signal handler as it
     * can not cope with interrupted signals ... */
    if (sigfillset(&_native_sig_set_dint) == -1) {
        err(EXIT_FAILURE, "native_interrupt_init: sigfillset");
    }
    /* used while executing interrupts and while a thread is not running */
    if (sigfillset(&_native_sig_set_all) == -1) {
        err(EXIT_FAILURE, "native_interrupt_init: sigfillset");
    }

    /* SIGUSR1 is intended for debugging purposes and shall always be
     * enabled */
    if (sigdelset(&_native_sig_set, SIGUSR1) == -1) {
        err(EXIT_FAILURE, "native_interrupt_init: sigdelset");
    }
    if (sigdelset(&_native_sig_set_dint, SIGUSR1) == -1) {
        err(EXIT_FAILURE, "native_interrupt_init: sigdelset");
    }

    /* SIGUSR1 is handled like a regular interrupt */
    if (sigaction(SIGUSR1, &sa, NULL)) {
        err(EXIT_FAILURE, "native_interrupt_init: sigaction");
    }

#if IS_USED(MODULE_CORE_SMP)
    /* inter-processor interrupts are enabled with interrupts, on all cores */
    if (sigfillset(&_native_sig_set_secondary) == -1) {
        err(EXIT_FAILURE, "native_interrupt_init: sigfillset");
    }
    if (sigdelset(&_native_sig_set, NATIVE_SIG_IPI) == -1
        || sigdelset(&_native_sig_set_secondary, NATIVE_SIG_IPI) == -1) {
        err(EXIT_FAILURE, "native_interrupt_init: sigdelset");
    }
    if (sigaction(NATIVE_SIG_IPI, &sa, NULL)) {
        err(EXIT_FAILURE, "native_interrupt_init: sigaction");
    }
#endif

    _native_pending_syscalls = 0;

    if (real_pipe(_signal_pipe_fd) == -1) {
        err(EXIT_FAILURE, "native_interrupt_init: pipe");
    }

    /* Allow for ctrl+c, kill and closing the terminal to always shut down
     * gracefully. As all host threads but the CPU owner block every signal,
     * these must not be blocked by the CPU owner either, otherwise the
     * process could not be terminated without SIGKILL. */
    static const int shutdown_signals[] = { SIGINT, SIGTERM, SIGHUP };
    sa.sa_sigaction = native_shutdown;
    for (unsigned i = 0; i < ARRAY_SIZE(shutdown_signals); i++) {
        int sig = shutdown_signals[i];
        if (sigdelset(&_native_sig_set, sig) == -1) {
            err(EXIT_FAILURE, "native_interrupt_init: sigdelset");
        }
#if IS_USED(MODULE_CORE_SMP)
        if (sigdelset(&_native_sig_set_secondary, sig) == -1) {
            err(EXIT_FAILURE, "native_interrupt_init: sigdelset");
        }
#endif
        if (sigdelset(&_native_sig_set_dint, sig) == -1) {
            err(EXIT_FAILURE, "native_interrupt_init: sigdelset");
        }
        if (sigaction(sig, &sa, NULL)) {
            err(EXIT_FAILURE, "native_interrupt_init: sigaction");
        }
    }

    puts("RIOT native interrupts/signals initialized.");
}
