/*
 * SPDX-FileCopyrightText: 2026 Technische Universität Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @{
 *
 * @file
 */

#include "embUnit.h"

#include "msg.h"
#include "mutex.h"
#include "thread.h"
#include "net/gnrc/netapi.h"
#include "net/gnrc/netapi/notify.h"
#include "net/gnrc/netreg.h"
#include "net/gnrc/pktbuf.h"

#include "tests-gnrc_netapi.h"

#define RCV_QUEUE_SIZE  (2U)    /* must be a power of two */

static msg_t _rcv_queue[RCV_QUEUE_SIZE];
static char _rcv_stack[THREAD_STACKSIZE_DEFAULT];
static mutex_t _rcv_block = MUTEX_INIT_LOCKED;

/* Receiver that is busy (blocked on a mutex, not in msg_receive()) while the
 * messages are dispatched, so they have to go into its (small) message queue.
 * Once unblocked it releases every packet it got. */
static void *_rcv_thread(void *arg)
{
    (void)arg;
    msg_t msg;

    msg_init_queue(_rcv_queue, RCV_QUEUE_SIZE);
    mutex_lock(&_rcv_block);
    while (msg_try_receive(&msg) == 1) {
        if (msg.type == GNRC_NETAPI_MSG_TYPE_RCV) {
            gnrc_pktbuf_release(msg.content.ptr);
        }
    }
    return NULL;
}

static gnrc_netreg_entry_t _rcv_entry;

/* start the busy receiver and fill its message queue with packets */
static void _start_rcv_and_fill_queue(void)
{
    /* higher priority than main: runs until it blocks on the mutex */
    kernel_pid_t pid = thread_create(_rcv_stack, sizeof(_rcv_stack),
                                     THREAD_PRIORITY_MAIN - 1, 0,
                                     _rcv_thread, NULL, "netapi_rcv");

    TEST_ASSERT(pid_is_valid(pid));
    gnrc_netreg_entry_init_pid(&_rcv_entry, GNRC_NETREG_DEMUX_CTX_ALL, pid);
    TEST_ASSERT_EQUAL_INT(0, gnrc_netreg_register(GNRC_NETTYPE_TEST, &_rcv_entry));

    for (unsigned i = 0; i < RCV_QUEUE_SIZE; i++) {
        gnrc_pktsnip_t *pkt = gnrc_pktbuf_add(NULL, "x", 1, GNRC_NETTYPE_TEST);

        TEST_ASSERT_NOT_NULL(pkt);
        TEST_ASSERT_EQUAL_INT(1, gnrc_netapi_dispatch_receive(GNRC_NETTYPE_TEST,
                                                              GNRC_NETREG_DEMUX_CTX_ALL,
                                                              pkt));
    }
}

/* let the receiver release the queued packets and terminate */
static void _stop_rcv(void)
{
    mutex_unlock(&_rcv_block);
    gnrc_netreg_unregister(GNRC_NETTYPE_TEST, &_rcv_entry);
}

static void set_up(void)
{
    gnrc_pktbuf_init();
}

/* A packet that cannot be dispatched because the receiver's message queue is
 * full must be released by gnrc_netapi_dispatch(), not leaked. */
static void test_netapi_dispatch__queue_full(void)
{
    _start_rcv_and_fill_queue();

    gnrc_pktsnip_t *pkt = gnrc_pktbuf_add(NULL, "x", 1, GNRC_NETTYPE_TEST);

    TEST_ASSERT_NOT_NULL(pkt);
    TEST_ASSERT_EQUAL_INT(1, gnrc_netapi_dispatch_receive(GNRC_NETTYPE_TEST,
                                                          GNRC_NETREG_DEMUX_CTX_ALL,
                                                          pkt));
    _stop_rcv();

    TEST_ASSERT(gnrc_pktbuf_is_empty());
}

/* A notification that cannot be delivered because the receiver's message
 * queue is full must not be waited for: gnrc_netapi_notify() has to return
 * (and must not count the receiver) instead of blocking forever. */
static void test_netapi_notify__queue_full(void)
{
    uint8_t data = 0;

    _start_rcv_and_fill_queue();

    TEST_ASSERT_EQUAL_INT(0, gnrc_netapi_notify(GNRC_NETTYPE_TEST,
                                                GNRC_NETREG_DEMUX_CTX_ALL,
                                                NETAPI_NOTIFY_L3_DISCOVERED,
                                                &data, sizeof(data)));
    _stop_rcv();

    TEST_ASSERT(gnrc_pktbuf_is_empty());
}

Test *tests_gnrc_netapi_tests(void)
{
    EMB_UNIT_TESTFIXTURES(fixtures) {
        new_TestFixture(test_netapi_dispatch__queue_full),
        new_TestFixture(test_netapi_notify__queue_full),
    };

    EMB_UNIT_TESTCALLER(gnrc_netapi_tests, set_up, NULL, fixtures);

    return (Test *)&gnrc_netapi_tests;
}

void tests_gnrc_netapi(void)
{
    TESTS_RUN(tests_gnrc_netapi_tests());
}
/** @} */
