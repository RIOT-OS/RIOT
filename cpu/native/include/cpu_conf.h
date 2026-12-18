/*
 * SPDX-FileCopyrightText: 2013 Ludwig Knüpfer <ludwig.knuepfer@fu-berlin.de>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @addtogroup cpu_native
 * @{
 */

/**
 * @file
 * @brief  Native CPU configuration
 * @author Ludwig Knüpfer <ludwig.knuepfer@fu-berlin.de>
 */

#ifdef __cplusplus
extern "C" {
#endif

/* MARK: - CPU-specific default stack sizes */
/**
 * @brief CPU-specific default stack sizes
 *
 * @todo TODO: tighten stack sizes
 *
 * @{
 */
/**
 * @brief Smallest thread stack the host C library accepts (`PTHREAD_STACK_MIN`)
 *
 * `PTHREAD_STACK_MIN` itself cannot be used here: since glibc 2.34 it expands to
 * a `sysconf()` call when `_GNU_SOURCE` is defined, as it is for native, which
 * breaks statically allocated thread stacks. glibc requires 128 KiB on aarch64
 * (to support 64 KiB pages) and 16 KiB on x86 and riscv64.
 */
#if defined(__aarch64__) || defined(DOXYGEN)
#  define NATIVE_HOST_STACKSIZE_MIN           (131072)
#else
#  define NATIVE_HOST_STACKSIZE_MIN           (16384)
#endif
#if !defined(THREAD_STACKSIZE_DEFAULT) || defined(DOXYGEN)
/**
 * @brief Default size of a thread stack
 *
 * The host thread backing a RIOT thread runs on the RIOT thread stack, which
 * must be at least `PTHREAD_STACK_MIN` and also holds the host thread's TLS,
 * libc internal state and signal frames.
 */
#  define THREAD_STACKSIZE_DEFAULT            (NATIVE_HOST_STACKSIZE_MIN + 16384)
#endif
/**
 * @name Small and tiny stack sizes
 *
 * Don't derive these from @ref THREAD_STACKSIZE_DEFAULT because every thread stack
 * must be larger than `PTHREAD_STACK_MIN` (see @ref NATIVE_HOST_STACKSIZE_MIN)
 * plus the control block.
 * @{
 */
#if !defined(THREAD_STACKSIZE_SMALL) || defined(DOXYGEN)
/**
 * @brief Size of a small thread stack
 */
#  define THREAD_STACKSIZE_SMALL              (NATIVE_HOST_STACKSIZE_MIN + 8192)
#endif
#if !defined(THREAD_STACKSIZE_TINY) || defined(DOXYGEN)
/**
 * @brief Size of a tiny thread stack
 */
#  define THREAD_STACKSIZE_TINY               (NATIVE_HOST_STACKSIZE_MIN + 4096)
#endif
/** @} */
/**
 * @brief Default size of idle thread stack
 */
#if !defined(THREAD_STACKSIZE_IDLE) || defined(DOXYGEN)
#  define THREAD_STACKSIZE_IDLE               (THREAD_STACKSIZE_DEFAULT)
#endif
/**
 * @brief Extra stack buffer capacity needed for `printf`
 */
#if !defined(THREAD_EXTRA_STACKSIZE_PRINTF) || defined(DOXYGEN)
#  define THREAD_EXTRA_STACKSIZE_PRINTF       (4096)
#endif
/**
 * @brief Extra stack buffer capacity needed for `printf` in floating-point operations
 */
#if !defined(THREAD_EXTRA_STACKSIZE_PRINTF_FLOAT) || defined(DOXYGEN)
#  define THREAD_EXTRA_STACKSIZE_PRINTF_FLOAT (4096)
#endif
/* for core/include/thread.h */
/**
 * @brief Minimum thread size
 */
#if !defined(THREAD_STACKSIZE_MINIMUM) || defined(DOXYGEN)
#  define THREAD_STACKSIZE_MINIMUM            (THREAD_STACKSIZE_DEFAULT)
#endif
/* native internal */
/**
 * @brief Size of stack used in ISR context
 */
#if !defined(ISR_STACKSIZE) || defined(DOXYGEN)
#  define ISR_STACKSIZE                       (THREAD_STACKSIZE_DEFAULT)
#endif
/** @} */

/* MARK: - Multi-core support */
/**
 * @name Multi-core support
 * @{
 */
/**
 * @brief Maximum number of emulated CPU cores (module `core_smp`)
 */
#define CPU_CORE_NUMOF_MAX                    (8)

/**
 * @brief Number of emulated CPU cores used by default
 *
 * Override with e.g. `CFLAGS += -DCONFIG_CORE_SMP_NUMOF=4`.
 */
#if !defined(CONFIG_CORE_SMP_NUMOF) || defined(DOXYGEN)
#  define CONFIG_CORE_SMP_NUMOF               (2)
#endif
/** @} */

/* MARK: - Networking constants */
/**
 * @name Networking constants
 * @{
 */
/**
 * @brief   Native internal Ethernet protocol number
 */
#define NATIVE_ETH_PROTO 0x1234

#if (defined(CONFIG_GNRC_PKTBUF_SIZE)) && (CONFIG_GNRC_PKTBUF_SIZE < 2048)
#   undef  CONFIG_GNRC_PKTBUF_SIZE
#   define CONFIG_GNRC_PKTBUF_SIZE     (2048)
#endif
/** @} */

/* MARK: - Native flash emulation */
/**
 * @name Native flash emulation
 * Use unusual parameters to trigger edge cases
 * @{
 */
/**
 * @brief Size of a single emulated flash page
 */
#if !defined(FLASHPAGE_SIZE) || defined(DOXYGEN)
#  define FLASHPAGE_SIZE                      (512)
#endif

/**
 * @brief Total number of emulated flash pages
 */
#if !defined(FLASHPAGE_NUMOF) || defined(DOXYGEN)
#  define FLASHPAGE_NUMOF                     (32)
#endif

/**
 * @brief Flashpage alignment
 *
 * The address passed to @ref flashpage_write must be a multiple of this constant.
 */
#if !defined(FLASHPAGE_WRITE_BLOCK_ALIGNMENT) || defined(DOXYGEN)
#  define FLASHPAGE_WRITE_BLOCK_ALIGNMENT     (8)
#endif
/**
 * @brief Flashpage block size
 *
 * When writing to flash, the data size must be a multiple of this constant.
 *
 * @see @ref flashpage_write
 */
#if !defined(FLASHPAGE_WRITE_BLOCK_SIZE) || defined(DOXYGEN)
#  define FLASHPAGE_WRITE_BLOCK_SIZE          (16)
#endif

/**
 * @brief Value of bytes in erased flash
 *
 * The flash is set to this constant when you call @ref flashpage_erase.
 */
#if !defined(FLASHPAGE_ERASE_STATE) || defined(DOXYGEN)
#  define FLASHPAGE_ERASE_STATE               (0x0)
#endif

/**
 * @brief Emulated flash buffer
 */
extern char _native_flash[FLASHPAGE_SIZE * FLASHPAGE_NUMOF];

/**
 * @brief Base buffer pointer to emulated flash
 */
#define CPU_FLASH_BASE ((uintptr_t)_native_flash)
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
