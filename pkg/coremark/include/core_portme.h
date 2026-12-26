/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     pkg_coremark
 * @{
 *
 * @file
 * @brief       CoreMark porting layer configuration for RIOT
 *
 * This file is included by the upstream CoreMark sources via `coremark.h`.
 * It replaces the `core_portme.h` file that is shipped with each of the
 * upstream example ports.
 *
 * @author      Christopher Büchse <christopher.buechse@tuhh.de>
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   Number of CoreMark iterations
 *
 * If set to 0 (the default), the number of iterations is determined
 * automatically so that the benchmark runs for at least 10 seconds, as
 * required by the CoreMark run rules.
 */
#ifndef CONFIG_COREMARK_ITERATIONS
#  define CONFIG_COREMARK_ITERATIONS    0
#endif

/** @brief  Iterations as expected by the upstream sources */
#define ITERATIONS          CONFIG_COREMARK_ITERATIONS

/** @brief  Floating point is available everywhere (in software if needed) */
#ifndef HAS_FLOAT
#  define HAS_FLOAT         1
#endif

/** @brief  time.h is not used, timing is done with ztimer */
#define HAS_TIME_H          0
/** @brief  clock() is not used, timing is done with ztimer */
#define USE_CLOCK           0
/** @brief  stdio.h is available */
#define HAS_STDIO           1
/** @brief  printf() is available */
#define HAS_PRINTF          1

/** @brief  Compiler version string */
#ifndef COMPILER_VERSION
#  if defined(__clang__)
#    define COMPILER_VERSION    __VERSION__
#  elif defined(__GNUC__)
#    define COMPILER_VERSION    "GCC" __VERSION__
#  else
#    define COMPILER_VERSION    "unknown"
#  endif
#endif

/**
 * @brief   Compiler flags string
 *
 * This is normally passed in by the package build system and reflects the
 * optimization flags used to compile the benchmark.
 */
#ifndef COMPILER_FLAGS
#  define COMPILER_FLAGS    "unknown"
#endif

/** @brief  Location of the benchmark data */
#ifndef MEM_LOCATION
#  define MEM_LOCATION      "STATIC"
#endif

/**
 * @name    CoreMark data types
 *
 * Fixed width types are used so that CoreMark works on 8, 16, 32 and 64 bit
 * platforms.
 * @{
 */
typedef uint8_t     ee_u8;      /**< unsigned 8 bit integer */
typedef int16_t     ee_s16;     /**< signed 16 bit integer */
typedef uint16_t    ee_u16;     /**< unsigned 16 bit integer */
typedef int32_t     ee_s32;     /**< signed 32 bit integer */
typedef uint32_t    ee_u32;     /**< unsigned 32 bit integer */
typedef double      ee_f32;     /**< 32 bit floating point */
typedef uintptr_t   ee_ptr_int; /**< unsigned integer pointer */
typedef size_t      ee_size_t;  /**< size data type */
/** @} */

/**
 * @brief   Align an address to a 32 bit boundary
 *
 * This is only used for the matrix data (16 and 32 bit integers), so 32 bit
 * alignment is sufficient on 64 bit platforms as well.
 */
#define align_mem(x)    (void *)(4 + (((ee_ptr_int)(x) - 1) & ~3))

/** @brief  Type returned by the timing functions (microseconds) */
#define CORETIMETYPE    ee_u32
/** @brief  Type returned by the timing functions (microseconds) */
typedef ee_u32 CORE_TICKS;

/** @brief  Seeds are taken from volatile variables */
#define SEED_METHOD     SEED_VOLATILE

/** @brief  Use a statically allocated memory block */
#define MEM_METHOD      MEM_STATIC

/**
 * @brief   Memory block for the benchmark data, defined in core_main.c
 *
 * The block starts with the list data, which contains pointers. Upstream
 * defines it as a plain `ee_u8` array without any alignment guarantee, which
 * can end up at an odd address (e.g. on MSP430 or with clang). The alignment
 * given in this prior declaration is applied to the upstream definition by
 * GCC and clang, so the upstream sources do not need to be modified.
 */
extern ee_u8 static_memblk[] __attribute__((aligned(_Alignof(max_align_t))));

/** @brief  Only a single context is supported */
#define MULTITHREAD     1
/** @brief  pthread is not used */
#define USE_PTHREAD     0
/** @brief  fork is not used */
#define USE_FORK        0
/** @brief  sockets are not used */
#define USE_SOCKET      0

/** @brief  The CoreMark main function does not take arguments */
#define MAIN_HAS_NOARGC     1
/** @brief  The CoreMark main function returns an int */
#define MAIN_HAS_NORETURN   0

/** @brief  Number of contexts, always 1 */
extern ee_u32 default_num_contexts;

/** @brief  Port specific data */
typedef struct CORE_PORTABLE_S {
    ee_u8 portable_id;  /**< Set to 1 by portable_init() */
} core_portable;

/**
 * @brief   Target specific initialization
 */
void portable_init(core_portable *p, int *argc, char *argv[]);

/**
 * @brief   Target specific finalization
 */
void portable_fini(core_portable *p);

#if !defined(PROFILE_RUN) && !defined(PERFORMANCE_RUN) && \
    !defined(VALIDATION_RUN)
#  if (TOTAL_DATA_SIZE == 1200) || defined(DOXYGEN)
#    define PROFILE_RUN     1   /**< Run with profile generation parameters */
#  elif (TOTAL_DATA_SIZE == 2000) || defined(DOXYGEN)
#    define PERFORMANCE_RUN 1   /**< Main performance benchmark */
#  else
#    define VALIDATION_RUN  1   /**< Verify the port and compiler to prevent cheating */
#  endif
#endif

#ifdef __cplusplus
}
#endif

/** @} */
