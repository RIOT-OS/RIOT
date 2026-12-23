/*
 * SPDX-FileCopyrightText: 2014 Freie Universität Berlin
 * SPDX-FileCopyrightText: 2017 HAW-Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     core_internal
 * @{
 *
 * @file
 * @brief       Common macros and compiler attributes/pragmas configuration
 *
 * @author      René Kijewski <rene.kijewski@fu-berlin.de>
 * @author      Michel Rottleuthner <michel.rottleuthner@haw-hamburg.de>
 */

#include <assert.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @def NORETURN
 * @brief The *NORETURN* keyword tells the compiler to assume that the function
 *        cannot return.
 */
#ifndef NORETURN
#  ifdef __GNUC__
#    define NORETURN __attribute__((noreturn))
#  else
#    define NORETURN
#  endif
#endif

/**
 * @def NONSTRING
 * @brief The `NONSTRING` keyword tells the compiler to assume that a char array
 *        is not used as c string. (Specifically: It does not need a terminating
 *        zero byte.)
 */
#ifndef NONSTRING
#  if ((__GNUC__ >= 15) || (__clang_major__ >= 21))
#    define NONSTRING __attribute__((nonstring))
#  else
#    define NONSTRING
#  endif
#endif

/**
 * @def PURE
 * @brief The function has no effects except the return value and its return
 *        value depends only on the parameters and/or global variables. Such a
 *        function can be subject to common subexpression elimination and loop
 *        optimization just as an arithmetic operator would be.
 */
#ifndef PURE
#  ifdef __GNUC__
#    define PURE __attribute__((pure))
#  else
#    define PURE
#  endif
#endif

/**
 * @def MAYBE_UNUSED
 * @brief tell the compiler something may be unused
 *        static functions, function arguments, local variables
 */
#ifndef MAYBE_UNUSED
#  ifdef __GNUC__
#    define MAYBE_UNUSED __attribute__((unused))
#  else
#    define MAYBE_UNUSED
#  endif
#endif

/**
 * @def       NO_SANITIZE_ARRAY
 * @brief     Tell the compiler that this array should be ignored during sanitizing.
 * @details   In special cases, e.g. XFA, the address sanitizer might interfere
 *            in a way that breaks the application. Use this macro to disable
 *            address sanitizing for a given variable. Currently only utilised
 *            by llvm.
 */
#if defined(__llvm__) || defined(__clang__)
#  define NO_SANITIZE_ARRAY __attribute__((no_sanitize("address")))
#else
#  define NO_SANITIZE_ARRAY
#endif

/**
 * @def       UNREACHABLE()
 * @brief     Tell the compiler that this line of code cannot be reached.
 * @details   Most useful in junction with #NORETURN.
 *            Use this if the compiler cannot tell that e.g.
 *            an assembler instruction causes a longjmp, or a write causes a reboot.
 */
#if ((__GNUC__ == 4) && (__GNUC_MINOR__ >= 5)) || (__GNUC__ >= 5) || defined(__clang__)
#  define UNREACHABLE() __builtin_unreachable()
#else
#  define UNREACHABLE()  do { /* nothing */ } while (1)
#endif

/**
 * @def       WARN_UNUSED_RESULT
 * @brief     Attribute to add to a function whose return value should not
 *            silently be discarded.
 *
 * @note      The textbook usecase is a function that may return an error where
 *            the caller is expected to handle that error.
 *
 * This attribute appears in the [GCC 3.4.3 doc][gcc-warn-unused-result]
 * and in the [clang 6.0.0 doc][clang-warn-unused-result], so it is supported
 * by all toolchains supported by RIOT. By using the macro instead of the
 * attribute itself, we can still port RIOT to other toolchains that lack this
 * attribute rather easily.
 *
 * [gcc-warn-unused-result]: https://gcc.gnu.org/onlinedocs/gcc-3.4.3/gcc/Function-Attributes.html
 * [clang-warn-unused-result]: https://releases.llvm.org/6.0.0/tools/clang/docs/AttributeReference.html#nodiscard-warn-unused-result-clang-warn-unused-result-gnu-warn-unused-result
 */
#define WARN_UNUSED_RESULT __attribute__((warn_unused_result))

/**
 * @brief   Disable -Wpedantic for the argument, but restore diagnostic
 *          settings afterwards
 * @param   ...     The expression that -Wpendantic should not apply to
 *
 * @warning This is intended for internal use only
 *
 * This is particularly useful when declaring non-strictly conforming
 * preprocessor macros, as the diagnostics need to be disabled where the
 * macro is evaluated, not where the macro is declared.
 */
#define WITHOUT_PEDANTIC(...) \
    _Pragma("GCC diagnostic push") \
    _Pragma("GCC diagnostic ignored \"-Wpedantic\"") \
    __VA_ARGS__ \
    _Pragma("GCC diagnostic pop")

/**
 * @brief   Declare a constant named @p identifier as anonymous `enum` that has
 *          the value @p const_expr
 *
 * @warning This is intended for internal use only
 *
 * This turns any expression that is constant and known at compile time into
 * a formal compile time constant. This allows e.g. using non-formally but
 * still constant expressions in `static_assert()`.
 */
#define DECLARE_CONSTANT(identifier, const_expr) \
    WITHOUT_PEDANTIC(enum { identifier = const_expr };)

#if DOXYGEN
/**
 * @brief   Check if given variable / expression is detected as compile time
 *          constant
 * @note    This might return 0 on compile time constant expressions if the
 *          compiler is not able to prove the constness at the given level
 *          of optimization.
 * @details This will return 0 if the used compiler does not support this
 * @warning This is intended for internal use only
 *
 * This allows providing two different implementations in C, with one being
 * more efficient if constant folding is used.
 */
#  define IS_CT_CONSTANT(expr) <IMPLEMENTATION>
#elif defined(__GNUC__)
/* both clang and gcc (which both define __GNUC__) support this */
#  define IS_CT_CONSTANT(expr) __builtin_constant_p(expr)
#else
#  define IS_CT_CONSTANT(expr) 0
#endif

/**
 * @brief   Emit an attribute (if supported by the compiler) that declares how
 *          a function will access its parameters
 *
 * @note    The annotation can be repeated for every applicable pair of pointer
 *          and size.
 * @param   mode        Any of: `read_only`, `read_write`, `write_only`, or
 *                      `none`
 * @param   ptr_idx     **Position** of the argument that points to the data
 *                      to access (e.g. 1 = first argument)
 * @param   size_idx    **Position** of the argument that gives the size in
 *                      terms of array elements (or bytes in case of `void *`)
 *
 * @note    This is supported in [GCC since 10.1.0](https://gcc.gnu.org/onlinedocs/gcc-10.1.0/gcc/Common-Function-Attributes.html).
 *          If the compiler does not support this attribute, it will be a no-op.
 */
#if DOXYGEN
#  define ACCESS(mode, ptr_idx, size_idx) implementation_defined
#elif defined(__has_attribute)
#  if __has_attribute(access)
#    define ACCESS(mode, ptr_idx, size_idx) __attribute__((access(mode, ptr_idx, size_idx)))
#  else
#    define ACCESS(mode, ptr_idx, size_idx)
#  endif
#else
#  define ACCESS(mode, ptr_idx, size_idx)
#endif

/**
 * @brief   Hint to the compiler that the condition @p x is likely taken
 *
 * @param[in] x     Condition that is likely taken
 *
 * @return result of @p x
 */
#define likely(x)       __builtin_expect((uintptr_t)(x), 1)

/**
 * @brief   Hint to the compiler that the condition @p x is likely not taken
 *
 * @param[in] x     Condition that is unlikely
 *
 * @return result of @p x
 */
#define unlikely(x)     __builtin_expect((uintptr_t)(x), 0)

/**
 * @brief   Behaves like an `assert()`, but tells the compiler that @p cond can
 *          never be false.
 *          This allows the compiler to optimize the code accordingly even when
 *          `NDEBUG` is set / with `DEVELHELP=0`.
 *
 * @warning When `NDEBUG` is set, @p cond being false will result in undefined
 *          behavior. (With `NDEBUG` not being set, a failed assertion panic
 *          will occur on @p cond being false instead.)
 *
 * @param[in] cond  Condition that is guaranteed to be true
 */
#define assume(cond) ((cond) ? (void)0 : (assert(0), UNREACHABLE()))

/**
 * @brief   Wrapper function to silence "comparison is always false due to limited
 *          range of data type" type of warning when the warning is caused by a
 *          preprocessor configuration value that may be zero.
 *
 * @param[in]   n   Variable that may be zero
 * @return      The same variable @p n
 */
static inline unsigned may_be_zero(unsigned n)
{
    return n;
}

/**
 * @brief   Intentionally loop forever without doing anything
 *
 * Use this instead of an empty `while (1) {}`, e.g. to wait for a reset that
 * was just triggered, or when there is nothing sensible left to do.
 *
 * @note    This does not disable interrupts. If they are enabled, ISRs and
 *          threads with a higher priority will still run.
 */
static inline __attribute__((always_inline)) NORETURN void loop_forever(void)
{
    while (1) {
        __asm__ volatile ("");
    }
}

#ifdef __cplusplus
}
#endif

/** @} */
