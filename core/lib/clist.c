/*
 * SPDX-FileCopyrightText: 2017 Inria
 * SPDX-FileCopyrightText: 2017 Freie Universität Berlin
 * SPDX-FileCopyrightText: 2017 Kaspar Schleiser <kaspar@schleiser.de>
 * SPDX-FileCopyrightText: 2026 Marian Buschsieweke
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     core_util
 * @{
 *
 * @file
 * @brief       clist helper implementations
 *
 * @author      Kaspar Schleiser <kaspar@schleiser.de>
 * @author      Marian Buschsieweke <marian.buschsieweke@posteo.net>
 *
 * @}
 */

#include <assert.h>
#include <stddef.h>
#include <stdint.h>

#include "clist.h"
#include "compiler_hints.h"

/**
 * @brief   Number of sorted sublists that can wait to be merged
 *
 * Slot `i` holds a sublist made from 2^i runs of the input, so with the
 * default of 16 the merges stay balanced for up to 2^16 runs (e.g. ~100k
 * nodes of random data). Beyond that the top slot just keeps growing, which
 * is still correct but slower. Each slot costs one pointer on the stack.
 */
#ifndef CONFIG_CLIST_SORT_SLOTS
#  define CONFIG_CLIST_SORT_SLOTS   16
#endif

/**
 * @brief   Sorted sublists waiting to be merged
 *
 * Runs are added like incrementing a binary counter: If bit `i` in
 * @ref pending_t::taken is set, `slot[i]` holds a sorted sublist made from
 * 2^i runs. Adding a run to a taken slot merges the two (the carry) and moves
 * on to the next slot. This way, only sublists of similar size get merged.
 */
typedef struct {
    /** sorted sublists, NULL terminated */
    clist_node_t *slot[CONFIG_CLIST_SORT_SLOTS];
    uint16_t taken;     /**< bit i is set if slot[i] is in use */
} pending_t;

static_assert((CONFIG_CLIST_SORT_SLOTS > 0) &&
              (CONFIG_CLIST_SORT_SLOTS <= sizeof(((pending_t *)0)->taken) * 8),
              "CONFIG_CLIST_SORT_SLOTS must be between 1 and the number of "
              "bits in pending_t::taken");

/**
 * @brief   Merge two sorted, NULL terminated lists into one
 *
 * On equal nodes, the node from @p a goes first, so that the sort is stable
 * when @p a holds the nodes that came first in the input.
 */
static clist_node_t *_merge(clist_node_t *a, clist_node_t *b,
                            clist_cmp_func_t cmp)
{
    clist_node_t *head = NULL;
    clist_node_t **tail = &head;

    while (a && b) {
        if (cmp(a, b) <= 0) {
            *tail = a;
            a = a->next;
        }
        else {
            *tail = b;
            b = b->next;
        }
        tail = &(*tail)->next;
    }

    *tail = a ? a : b;
    return head;
}

/**
 * @brief   Cut the longest sorted run off the start of the NULL terminated
 *          list @p *list
 *
 * A strictly descending run is reversed, so that sorted and reverse sorted
 * input is consumed in one go. Equal nodes never end up in a descending run,
 * so this does not affect stability.
 *
 * @param[in,out]   list    List to take the run from, updated to the rest
 * @param[in]       cmp     Comparison function
 *
 * @return  the run as a sorted, NULL terminated list
 */
static clist_node_t *_take_run(clist_node_t **list, clist_cmp_func_t cmp)
{
    clist_node_t *run = *list;
    clist_node_t *last = run;
    clist_node_t *next = run->next;

    if (next && (cmp(last, next) > 0)) {
        /* strictly descending: reverse by pushing to the front of run */
        do {
            last->next = next->next;
            next->next = run;
            run = next;
            next = last->next;
        } while (next && (cmp(run, next) > 0));
    }
    else {
        while (next && (cmp(last, next) <= 0)) {
            last = next;
            next = next->next;
        }
    }

    last->next = NULL;
    *list = next;
    return run;
}

/**
 * @brief   Add the sorted @p run to the @p pending sublists
 *
 * @p run must hold nodes that came later in the input than all nodes already
 * pending.
 */
static void _push_run(pending_t *pending, clist_node_t *run,
                      clist_cmp_func_t cmp)
{
    unsigned i = 0;

    while (pending->taken & (1U << i)) {
        /* slot[i] holds nodes earlier in the input: pass it first */
        run = _merge(pending->slot[i], run, cmp);
        if (i == CONFIG_CLIST_SORT_SLOTS - 1) {
            /* no slot left above: let the top slot grow */
            break;
        }
        i++;
    }

    pending->slot[i] = run;
    /* the slots below i have been merged into slot[i]: clear their bits */
    pending->taken = ((pending->taken >> i) | 1U) << i;
}

/**
 * @brief   Merge all @p pending sublists into one sorted list
 */
static clist_node_t *_merge_pending(pending_t *pending, clist_cmp_func_t cmp)
{
    clist_node_t *sorted = NULL;
    uint16_t taken = pending->taken;

    /* the higher the slot, the earlier its nodes were in the input */
    for (unsigned i = 0; taken; i++, taken >>= 1) {
        if (taken & 1U) {
            sorted = _merge(pending->slot[i], sorted, cmp);
        }
    }

    return sorted;
}

/**
 * @brief   Turn the non-empty circular @p list into a NULL terminated list
 *
 * @return  the first node of the list
 */
static clist_node_t *_open_ring(clist_node_t *list)
{
    clist_node_t *first = list->next->next;

    list->next->next = NULL;
    return first;
}

/**
 * @brief   Turn the NULL terminated list starting at @p first back into the
 *          circular @p list
 *
 * @pre     @p first is not `NULL`
 */
static void _close_ring(clist_node_t *list, clist_node_t *first)
{
    assume(first != NULL);
    clist_node_t *last = first;

    while (last->next) {
        last = last->next;
    }

    last->next = first;
    list->next = last;
}

void clist_sort(clist_node_t *list, clist_cmp_func_t cmp)
{
    if (clist_is_empty(list)) {
        return;
    }

    clist_node_t *unsorted = _open_ring(list);

    /* bottom-up merge sort of the sorted runs found in the input */
    pending_t pending;
    pending.taken = 0;  /* no need to initialize the slots */

    do {
        _push_run(&pending, _take_run(&unsorted, cmp), cmp);
    } while (unsorted);

    _close_ring(list, _merge_pending(&pending, cmp));
}
