/*
 * SPDX-FileCopyrightText: 2016 Kaspar Schleiser <kaspar@schleiser.de>
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup     core_util
 * @brief       Cross File Arrays
 * @{
 *
 * This macro, in combination with an entry in the linker scripts, allows the
 * definition of constant arrays to be spread over multiple C compilation
 * units. These arrays are called "cross-file arrays" or short xfa.
 *
 * @experimental This API is considered experimental and will probably change
 *               without notice!
 *
 * @file
 * @author      Kaspar Schleiser <kaspar@schleiser.de>
 */

#include <inttypes.h>
#include "compiler_hints.h"

/*
 * Unfortunately, current gcc trips over accessing XFA's because of their
 * zero-size start/end array that are used of symbol markers, with an "array
 * index out of bounds" warning.  So until a solution for that is found, we
 * need to disable array bounds checks for files using XFAs.
 */
#ifndef DOXYGEN
_Pragma("GCC diagnostic ignored \"-Warray-bounds\"")
#endif

/**
 * @brief helper macro for other XFA_* macros
 *
 * @internal
 */
#ifndef __APPLE__
#  define _XFA(type, name, prio) \
      NO_SANITIZE_ARRAY \
      __attribute__((used, section(".xfa." #name "." #prio))) _Alignas(type) type

/**
 * @brief helper macro for other XFA_* macros
 *
 * @internal
 */
#  define _XFA_CONST(type, name, prio) \
      NO_SANITIZE_ARRAY \
      __attribute__((used, section(".roxfa." #name "." #prio))) _Alignas(type) type

#else /* __APPLE__ */
/*
 * Mach-O limits section names to 16 characters and the linker knows no linker
 * scripts. So all XFAs share a section, and a label tells the XFA and priority
 * of each element:
 *
 *     ___xfa$<xfa>$<prio>$<counter>
 *
 * cpu/native/dist/xfa_darwin.sh collects these labels before linking, lets the
 * linker sort the elements and adds an alias of the first one as start of the
 * XFA. The name of the element is not known to the macro, so there are two ways
 * to tell which element a label belongs to:
 *
 * - GCC passes the section to the assembler as is, that allows to put the label
 *   right in front of the element.
 * - Clang checks the section. The counter is part of the section name instead,
 *   and the linker merges these sections afterwards. Old linkers can't do that.
 */
#  define _XFA_STR_(x)    #x
#  define _XFA_STR(x)     _XFA_STR_(x)
#  define _XFA_CAT_(a, b) a ## b
#  define _XFA_CAT(a, b)  _XFA_CAT_(a, b)
#  define _XFA_LABEL(name, prio, counter) \
      "___xfa$" #name "$" #prio "$" _XFA_STR(counter)
#  ifdef __clang__
#    define _XFA_DARWIN(sect, type, name, prio, counter) \
        NO_SANITIZE_ARRAY \
        __attribute__((used, section("__TEXT,__xfa_meta"))) \
        static const char _XFA_CAT(_xfa_label_, counter) \
        __asm__(_XFA_LABEL(name, prio, counter)) = 0; \
        NO_SANITIZE_ARRAY \
        __attribute__((used, section("__DATA," sect "_" _XFA_STR(counter)))) _Alignas(type) type
#  else
#    define _XFA_DARWIN(sect, type, name, prio, counter) \
        NO_SANITIZE_ARRAY \
        __attribute__((used, section("__DATA," sect "\n\"" _XFA_LABEL(name, prio, counter) "\":"))) \
        _Alignas(type) type
#  endif
#  define _XFA(type, name, prio)          _XFA_DARWIN("__xfa", type, name, prio, __COUNTER__)
#  define _XFA_CONST(type, name, prio)    _XFA_DARWIN("__roxfa", type, name, prio, __COUNTER__)
/* the end marker takes the space of an element, as there are no empty symbols */
#  define _XFA_INIT_DARWIN(xfa_macro, type, name) \
      _Pragma("GCC diagnostic push") \
      _Pragma("GCC diagnostic ignored \"-Wpedantic\"") \
      extern type name []; \
      extern type name ## _end []; \
      xfa_macro(type, name, 9_) name ## _end [1] = {}; \
      _Pragma("GCC diagnostic pop") \
      extern const unsigned __xfa_dummy
#endif /* __APPLE__ */

/**
 * @brief Define a read-only cross-file array
 *
 * This macro defines the symbols necessary to use XFA_START() and XFA_END().
 * It needs to be part of one single compilation unit.
 *
 * The pragmas prevent these errors:
 *
 *     error: ISO C forbids empty initializer braces
 *     error: ISO C forbids zero-size array ‘xfatest_const_end’
 *
 * @param[in]   type    type of the cross-file array
 * @param[in]   name    name of the cross-file array
 */
#ifndef __APPLE__
#  define XFA_INIT_CONST(type, name) \
      _Pragma("GCC diagnostic push") \
      _Pragma("GCC diagnostic ignored \"-Wpedantic\"") \
      _XFA_CONST(type, name, 0_) name [0] = {}; \
      _XFA_CONST(type, name, 9_) name ## _end [0] = {}; \
      _Pragma("GCC diagnostic pop") \
      extern const unsigned __xfa_dummy
#else
#  define XFA_INIT_CONST(type, name) _XFA_INIT_DARWIN(_XFA_CONST, type, name)
#endif

/**
 * @brief Define a writable cross-file array
 *
 * This macro defines the symbols necessary to use XFA_START() and XFA_END().
 * It needs to be part of one single compilation unit.
 *
 * The pragmas prevent these errors:
 *
 *     error: ISO C forbids empty initializer braces
 *     error: ISO C forbids zero-size array ‘xfatest_end’
 *
 * @param[in]   type    type of the cross-file array
 * @param[in]   name    name of the cross-file array
 */
#ifndef __APPLE__
#  define XFA_INIT(type, name) \
      _Pragma("GCC diagnostic push") \
      _Pragma("GCC diagnostic ignored \"-Wpedantic\"") \
      _XFA(type, name, 0_) name [0] = {}; \
      _XFA(type, name, 9_) name ## _end [0] = {}; \
      _Pragma("GCC diagnostic pop") \
      extern const unsigned __xfa_dummy
#else
#  define XFA_INIT(type, name) _XFA_INIT_DARWIN(_XFA, type, name)
#endif

/**
 * @brief Declare an external read-only cross-file array
 *
 * This macro defines the symbols necessary to use XFA_START() and XFA_END().
 * Think of this as XFA_INIT() but with "extern" keyword.
 * It is supposed to be used in compilation units where the cross file array is
 * being accessed, but not defined using XFA_INIT.
 *
 * @param[in]   type    type of the cross-file array
 * @param[in]   name    name of the cross-file array
 */
#define XFA_USE_CONST(type, name) \
    XFA_USE(type, name)

/**
 * @brief Declare an external writable cross-file array
 *
 * This macro defines the symbols necessary to use XFA_START() and XFA_END().
 * Think of this as XFA_INIT() but with "extern" keyword.
 * It is supposed to be used in compilation units where the cross file array is
 * being accessed, but not defined using XFA_INIT.
 *
 * @param[in]   type    type of the cross-file array
 * @param[in]   name    name of the cross-file array
 */
#define XFA_USE(type, name) \
    extern type name []; \
    extern type name ## _end []

/**
 * @brief Define variable in writable cross-file array
 *
 * Variables will end up sorted by prio.
 *
 * Add this to the type in a variable definition, e.g.:
 *
 *     XFA(driver_params_t, driver_params, 0) _onboard = { .pin=42 };
 *
 * @param[in]   type        type of the xfa elements
 * @param[in]   xfa_name    name of the xfa
 * @param[in]   prio        priority within the xfa
 */
#define XFA(type, xfa_name, prio) _XFA(type, xfa_name, 5_ ## prio)

/**
 * @brief Define variable in read-only cross-file array
 *
 * Variables will end up sorted by prio.
 *
 * Add this to the type in a variable definition, e.g.:
 *
 *     XFA(driver_params_t, driver_params, 0) _onboard = { .pin=42 };
 *
 * @param[in]   type        type of the xfa elements
 * @param[in]   xfa_name    name of the xfa
 * @param[in]   prio        priority within the xfa
 */
#define XFA_CONST(type, xfa_name, prio) _XFA_CONST(type, xfa_name, 5_ ## prio)

/**
 * @brief Add a pointer to cross-file array
 *
 * Pointers will end up sorted by prio.
 *
 * @note This implementation uses the __typeof__() C extension.
 *       It is available both in GCC and LLVM, and both don't complain with
 *       plain "-std=c11". If deemed necessary, use of __typeof__ can be removed
 *       and the type can be added as parameter, at the cost of much less
 *       convenience.
 *
 * @param[in]   xfa_name    name of the xfa
 * @param[in]   prio        priority within the xfa
 * @param[in]   name        symbol name
 * @param[in]   entry       pointer variable to add to xfa
 */
#define XFA_ADD_PTR(xfa_name, prio, name, entry) \
    _XFA_CONST(__typeof__(entry), xfa_name, 5_ ## prio) \
    xfa_name ## _ ## prio ## _ ## name = entry

/**
 * @brief Calculate number of entries in cross-file array
 */
#define XFA_LEN(type, \
                name) (((uintptr_t)name ## _end - (uintptr_t)name) / \
                       sizeof(type))

#ifdef __cplusplus
extern "C" {
#endif
/* making externc happy */
#ifdef __cplusplus
}
#endif

/** @} */
