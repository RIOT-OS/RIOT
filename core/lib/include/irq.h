/*
 * SPDX-FileCopyrightText: 2013 Freie Universität Berlin
 * SPDX-FileCopyrightText: 2019 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#ifndef IRQ_H
#define IRQ_H

/**
 * @defgroup    core_irq     IRQ Handling
 * @ingroup     core
 * @brief       Provides an API to control interrupt processing
 *
 * @warning     Use @ref irq_disable and @ref irq_restore sparingly. Disabling
 *              interrupts stops all interrupt processing and thus increases
 *              the interrupt latency of the whole system. On multi-core
 *              systems it additionally has to exclude all other cores from
 *              the kernel, which serializes them.
 *              To protect shared data, prefer the most specific tool instead:
 *              - @ref mutex_t for data shared between threads only,
 *              - @ref sys_atomic_utils for single integers and flags,
 *              - @ref core_spin_lock for data shared between threads and
 *                interrupt service routines.
 * @{
 *
 * @file
 * @brief       IRQ driver interface
 *
 * @author      Freie Universität Berlin, Computer Systems & Telematics
 * @author      Hauke Petersen <hauke.petersen@fu-berlin.de>
 */

#include <stdbool.h>
#include "cpu_conf.h"
#include "modules.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef IRQ_API_INLINED
#  define MAYBE_INLINE static inline __attribute__((always_inline))
#else
#  define MAYBE_INLINE
#endif /* IRQ_API_INLINED */

#if !IS_USED(MODULE_CORE_SMP) || defined(DOXYGEN)
#ifndef IRQ_API_INLINED
/**
 * @brief   This function sets the IRQ disable bit in the status register
 *
 * @return  Previous value of status register. The return value should not be
 *          interpreted as a boolean value. The actual value is only
 *          significant for irq_restore().
 *
 * @note    Consider using a spin lock (@ref spin_lock_irqsave) to protect
 *          a specific object instead, see @ref core_irq.
 *
 * @see     irq_restore
 */
MAYBE_INLINE unsigned irq_disable(void);

/**
 * @brief   This function clears the IRQ disable bit in the status register
 *
 * @return  Previous value of status register. The return value should not be
 *          interpreted as a boolean value. The actual value is only
 *          significant for irq_restore().
 *
 * @warning This function is here primarily for internal use, and for
 *          compatibility with the Arduino environment (which lacks the
 *          "disable / restore" concept. Enabling interrupts when a different
 *          component disabled them can easily cause unintended behavior there.
 *
 *          Use @ref irq_restore instead.
 */
MAYBE_INLINE unsigned irq_enable(void);

/**
 * @brief   This function restores the IRQ disable bit in the status register
 *          to the value contained within passed state
 *
 * @param[in] state   state to restore
 *
 * @see     irq_disable
 */
MAYBE_INLINE void irq_restore(unsigned state);

/**
 * @brief   Test if IRQs are currently enabled
 *
 * @warning Use this function from thread context only. When used in interrupt
 *          context the returned state may be incorrect.
 *
 * @return  false if IRQs are currently disabled
 * @return  true if IRQs are currently enabled
 */
MAYBE_INLINE bool irq_is_enabled(void);

/**
 * @brief   Check whether called from interrupt service routine
 * @return  true, if in interrupt service routine, false if not
 */
MAYBE_INLINE bool irq_is_in(void);

#else
#  include "irq_arch.h" /* IWYU pragma: export */
#endif                  /* IRQ_API_INLINED */

/**
 * @name    Interrupt control of the calling CPU core only
 *
 * On single-core systems, these are identical to @ref irq_disable,
 * @ref irq_enable, @ref irq_restore and @ref irq_is_enabled.
 *
 * On multi-core systems, @ref irq_disable additionally has to exclude all
 * other cores from the kernel. The functions below only change the interrupt
 * state of the calling core and thus stay as cheap as on single-core systems.
 * Use them for timing critical sequences (e.g. accessing timing sensitive
 * registers) that only need to keep the calling core from being interrupted,
 * but do not access data shared with other threads.
 *
 * With the module `core_smp`, the architecture implements them, and
 * @ref irq_disable and friends are implemented on top of them, see
 * @ref core_smp.
 *
 * @note    Without `core_smp`, these are macros, as some architectures
 *          include this header before defining @ref irq_disable and friends.
 * @{
 */
/**
 * @brief   Disable interrupts on the calling CPU core only
 *
 * @return  State to pass to @ref irq_local_restore
 */
#define irq_local_disable()         irq_disable()

/**
 * @brief   Enable interrupts on the calling CPU core only
 *
 * @return  State to pass to @ref irq_local_restore
 */
#define irq_local_enable()          irq_enable()

/**
 * @brief   Restore the interrupt state of the calling CPU core
 *
 * @param[in]   state   return value of @ref irq_local_disable or
 *                      @ref irq_local_enable
 */
#define irq_local_restore(state)    irq_restore(state)

/**
 * @brief   Test if interrupts are enabled on the calling CPU core
 *
 * @return  true if interrupts are enabled on the calling core
 */
#define irq_local_is_enabled()      irq_is_enabled()
/** @} */

#else /* MODULE_CORE_SMP */

/* With core_smp, the architecture implements the irq_local_*() functions
 * and irq_is_in(), the core implements the rest on top of them. */
unsigned irq_disable(void);
unsigned irq_enable(void);
void irq_restore(unsigned state);
bool irq_is_enabled(void);

#  ifdef IRQ_API_INLINED
#    include "irq_arch.h" /* IWYU pragma: export */
#  else
unsigned irq_local_disable(void);
unsigned irq_local_enable(void);
void irq_local_restore(unsigned state);
bool irq_local_is_enabled(void);
bool irq_is_in(void);
#  endif
#endif /* MODULE_CORE_SMP */

#ifdef __cplusplus
}
#endif

/** @} */
#endif /* IRQ_H */
