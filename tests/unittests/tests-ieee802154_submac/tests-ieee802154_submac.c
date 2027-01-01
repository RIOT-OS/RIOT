/*
 * SPDX-FileCopyrightText: 2026 Stepan Konoplev
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @{
 *
 * @file
 */

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "embUnit.h"
#include "net/ieee802154.h"
#include "net/ieee802154/submac.h"

#include "radio_mock.h"
#include "tests-ieee802154_submac.h"

/**
 * @brief Number of retransmissions after which the SubMAC gives up
 */
#define TEST_MAX_RETRANS    CONFIG_IEEE802154_DEFAULT_MAX_FRAME_RETRANS

/**
 * @brief Value for `acked_transmission` of @ref _send to never acknowledge the frame
 */
#define TEST_NO_ACK         (0U)

/**
 * @brief Sequence number of the test frame and its ACK
 */
#define TEST_SEQ            (42U)

/**
 * @brief Maximum number of events per frame, prevents endless loops
 *
 * Each transmission needs up to three steps: TX done, and either the ACK timeout or
 * indicating and delivering the ACK. The limit is higher than required, so that the
 * tests also notice extra transmissions.
 */
#define TEST_MAX_EVENTS     (4U * (TEST_MAX_RETRANS + 1U))

/**
 * @brief Minimal radio
 */
#define TEST_CAPS_BASIC     (IEEE802154_CAP_24_GHZ | \
                             IEEE802154_CAP_PHY_OQPSK | \
                             IEEE802154_CAP_IRQ_TX_DONE)

/**
 * @brief Radio that does CSMA-CA but leaves retransmissions to the SubMAC
 */
#define TEST_CAPS_CSMA_CA   (TEST_CAPS_BASIC | IEEE802154_CAP_AUTO_CSMA)

/**
 * @brief Radio that does CSMA-CA and retransmissions but does not report their number
 */
#define TEST_CAPS_RETRANS   (TEST_CAPS_CSMA_CA | IEEE802154_CAP_FRAME_RETRANS)

/**
 * @brief Radio that does CSMA-CA and retransmissions and reports their number
 */
#define TEST_CAPS_RETRANS_INFO  (TEST_CAPS_RETRANS | IEEE802154_CAP_FRAME_RETRANS_INFO)

static const ieee802154_radio_ops_t _ops_csma_ca = RADIO_MOCK_OPS(TEST_CAPS_CSMA_CA);
static const ieee802154_radio_ops_t _ops_frame_retrans = RADIO_MOCK_OPS(TEST_CAPS_RETRANS);
static const ieee802154_radio_ops_t _ops_frame_retrans_info =
    RADIO_MOCK_OPS(TEST_CAPS_RETRANS_INFO);

static ieee802154_submac_t _submac;
static radio_mock_t _radio_mock;

/**
 * @brief What the SubMAC requested from the radio, recorded by the hooks
 */
static struct {
    unsigned write_calls;               /**< number of frames written to the radio */
    unsigned transmit_calls;            /**< number of requested transmissions */
    int frame_retrans;                  /**< last value of set_frame_retrans(), -1 if not called */
} _radio_stats;

/**
 * @brief State of the mocked upper layer
 */
static struct {
    bool ack_timer_armed;               /**< ACK timer is running */
    unsigned ack_timer_set_calls;       /**< number of times the ACK timer was started */
    unsigned tx_done_calls;             /**< number of TX done callbacks */
    int tx_done_status;                 /**< status of the last TX done callback */
    ieee802154_tx_info_t tx_done_info;  /**< info of the last TX done callback */
} _upper_layer;

/**
 * @brief ACK timer is implemented by the user of the SubMAC. Fire it only when the test needs that.
 */
void ieee802154_submac_ack_timer_set(ieee802154_submac_t *submac)
{
    (void)submac;

    _upper_layer.ack_timer_armed = true;
    _upper_layer.ack_timer_set_calls++;
}

void ieee802154_submac_ack_timer_cancel(ieee802154_submac_t *submac)
{
    (void)submac;

    _upper_layer.ack_timer_armed = false;
}

/**
 * @brief Callback for RX Done of the SubMAC.
 */
static void _rx_done(ieee802154_submac_t *submac)
{
    (void)submac;
}

/**
 * @brief Callback for TX Done of the SubMAC.
 */
static void _tx_done(ieee802154_submac_t *submac, int status, ieee802154_tx_info_t *info)
{
    (void)submac;

    _upper_layer.tx_done_calls++;
    _upper_layer.tx_done_status = status;

    if (info) {
        /* copy the info since it's invalid after the callback */
        _upper_layer.tx_done_info = *info;
    }
}

static const ieee802154_submac_cb_t _submac_cb = {
    .rx_done = _rx_done,
    .tx_done = _tx_done,
};

/**
 * @brief Forward the events of the radio to the SubMAC
 *
 * @note This function gets called by the mock via @ref radio_mock_process_event.
 */
static void _radio_cb(ieee802154_dev_t *hal, ieee802154_trx_ev_t ev)
{
    (void)hal;

    switch (ev) {
    case IEEE802154_RADIO_CONFIRM_TX_DONE:
        ieee802154_submac_tx_done_cb(&_submac);
        break;
    case IEEE802154_RADIO_INDICATION_RX_DONE:
        ieee802154_submac_rx_done_cb(&_submac);
        break;
    default:
        break;
    }
}

/**
 * @brief Hook for counting frames written to the radio
 */
static int _write(ieee802154_dev_t *hal, const iolist_t *psdu)
{
    (void)hal;
    (void)psdu;

    _radio_stats.write_calls++;
    return 0;
}

/**
 * @brief Hook to indicate TX done for every requested transmission
 */
static int _request_op_tx_done(ieee802154_dev_t *hal, ieee802154_hal_op_t op, void *ctx)
{
    (void)ctx;

    if (op == IEEE802154_HAL_OP_TRANSMIT) {
        _radio_stats.transmit_calls++;
        radio_mock_indicate(hal, IEEE802154_RADIO_CONFIRM_TX_DONE);
    }

    return 0;
}

/**
 * @brief Hook to record the configured number of retransmissions
 */
static int _set_frame_retrans(ieee802154_dev_t *hal, uint8_t retrans)
{
    (void)hal;

    _radio_stats.frame_retrans = retrans;
    return 0;
}

/**
 * @brief Hook to simulate reading an incoming ACK frame
 */
static int _read_ack(ieee802154_dev_t *hal, void *buf, size_t size, ieee802154_rx_info_t *info)
{
    static const uint8_t ack[] = { IEEE802154_FCF_TYPE_ACK, 0x00, TEST_SEQ };

    (void)hal;
    (void)info;

    if (buf == NULL) {
        return 0;
    }

    if (size < sizeof(ack)) {
        return -ENOBUFS;
    }

    memcpy(buf, ack, sizeof(ack));
    return sizeof(ack);
}

/**
 * @brief Hook to confirm a transmission as successful
 */
static int _confirm_op_tx_success(ieee802154_dev_t *hal, ieee802154_hal_op_t op, void *ctx)
{
    (void)hal;

    if (op == IEEE802154_HAL_OP_TRANSMIT && ctx) {
        ieee802154_tx_info_t *info = ctx;
        info->status = TX_STATUS_SUCCESS;
        info->retrans = 0;
    }

    return 0;
}

/**
 * @brief Hook to confirm a transmission as not acknowledged after all retransmissions
 */
static int _confirm_op_tx_no_ack(ieee802154_dev_t *hal, ieee802154_hal_op_t op, void *ctx)
{
    (void)hal;

    if (op == IEEE802154_HAL_OP_TRANSMIT && ctx) {
        ieee802154_tx_info_t *info = ctx;
        info->status = TX_STATUS_NO_ACK;
        info->retrans = TEST_MAX_RETRANS;
    }

    return 0;
}

/**
 * @brief Hook set which lets every transmission succeed
 */
static const ieee802154_radio_ops_t _hooks_basic = {
    .write = _write,
    .request_op = _request_op_tx_done,
    .confirm_op = _confirm_op_tx_success,
    .set_frame_retrans = _set_frame_retrans,
};

/**
 * @brief Hook set which lets every transmission succeed and received frames are ACKs
 */
static const ieee802154_radio_ops_t _hooks_read_ack = {
    .write = _write,
    .request_op = _request_op_tx_done,
    .confirm_op = _confirm_op_tx_success,
    .set_frame_retrans = _set_frame_retrans,
    .read = _read_ack,
};

/**
 * @brief Hook set for the radio to wait for the ACK by itself and report that there was none
 */
static const ieee802154_radio_ops_t _hooks_no_ack = {
    .write = _write,
    .request_op = _request_op_tx_done,
    .confirm_op = _confirm_op_tx_no_ack,
    .set_frame_retrans = _set_frame_retrans,
};

/**
 * @brief Set up the SubMAC with a mocked radio and reset all recorded state
 *
 * @note Call this at the start of every test, so that the tests are independent of each other.
 *
 * @param[in] ops    HAL operations and capabilities of the radio
 * @param[in] hooks  behavior of the radio
 */
static void _set_up(const ieee802154_radio_ops_t *ops, const ieee802154_radio_ops_t *hooks)
{
    static const network_uint16_t short_addr = { .u8 = { 0x12, 0x34 } };
    /* arbitrary addresses, the mock does not filter frames */
    static const eui64_t ext_addr = { .uint8 = { 0x02, 0, 0, 0, 0, 0, 0x12, 0x34 } };

    memset(&_submac, 0, sizeof(_submac));
    memset(&_radio_mock, 0, sizeof(_radio_mock));
    memset(&_radio_stats, 0, sizeof(_radio_stats));
    memset(&_upper_layer, 0, sizeof(_upper_layer));
    /* invalid values, to notice if the SubMAC does not report them */
    _radio_stats.frame_retrans = -1;
    _upper_layer.tx_done_status = -1;
    memset(&_upper_layer.tx_done_info, -1, sizeof(_upper_layer.tx_done_info));

    _radio_mock.hooks = hooks;
    _submac.dev.driver = ops;
    _submac.dev.priv = &_radio_mock;
    _submac.dev.cb = _radio_cb;
    _submac.cb = &_submac_cb;

    TEST_ASSERT_EQUAL_INT(0, ieee802154_submac_init(&_submac, &short_addr, &ext_addr));
}

/**
 * @brief Send a frame and deliver events until the SubMAC reports TX done
 *
 * @param[in] ack_req            request an ACK
 * @param[in] acked_transmission transmission that is acknowledged, starting from 1.
 *                               The ACK timer fires for all others. Use TEST_NO_ACK to
 *                               never acknowledge the frame.
 */
static void _send(bool ack_req, unsigned acked_transmission)
{
    uint8_t frame[] = {
        IEEE802154_FCF_TYPE_DATA | (ack_req ? IEEE802154_FCF_ACK_REQ : 0),
        IEEE802154_FCF_VERS_V1, TEST_SEQ, 0xab, 0xcd,
    };

    iolist_t psdu = { .iol_base = frame, .iol_len = sizeof(frame) };

    ieee802154_send(&_submac, &psdu);

    for (unsigned i = 0; i < TEST_MAX_EVENTS && _upper_layer.tx_done_calls == 0; i++) {
        if (radio_mock_process_event(&_submac.dev)) {
            continue;
        }

        if (_upper_layer.ack_timer_armed && _radio_stats.transmit_calls == acked_transmission) {
            radio_mock_indicate(&_submac.dev, IEEE802154_RADIO_INDICATION_RX_DONE);
        }
        else if (_upper_layer.ack_timer_armed) {
            _upper_layer.ack_timer_armed = false;
            ieee802154_submac_ack_timeout_fired(&_submac);
        }
    }

    TEST_ASSERT_EQUAL_INT(1, _upper_layer.tx_done_calls);
}

/**
 * @brief Test the worst case of retransmissions which is when the other node is not responding.
 */
static void test_submac_retrans__no_ack(void)
{
    /* The mock should not perform retransmissions on itself */
    _set_up(&_ops_csma_ca, &_hooks_basic);
    /* For retransmissions an ACK should be requested */
    _send(true, TEST_NO_ACK);

    /* No ACK was reported so submac should report TX_STATUS_NO_ACK */
    TEST_ASSERT_EQUAL_INT(TX_STATUS_NO_ACK, _upper_layer.tx_done_status);
    TEST_ASSERT_EQUAL_INT(TX_STATUS_NO_ACK, _upper_layer.tx_done_info.status);
    /* The frame should be transmitted at least once + the configured retransmission value */
    TEST_ASSERT_EQUAL_INT(1 + TEST_MAX_RETRANS, _radio_stats.transmit_calls);
    TEST_ASSERT_EQUAL_INT(1 + TEST_MAX_RETRANS, _upper_layer.ack_timer_set_calls);
    TEST_ASSERT_EQUAL_INT(TEST_MAX_RETRANS, _upper_layer.tx_done_info.retrans);
    /* the radio keeps the frame, it must not be written for a retransmission */
    TEST_ASSERT_EQUAL_INT(1, _radio_stats.write_calls);
}

/**
 * @brief The SubMAC stops as soon as an ACK arrives and reports the retransmissions so far
 */
static void test_submac_retrans__ack_after_n_retransmissions(void)
{
    for (unsigned retransmissions = 0; retransmissions <= TEST_MAX_RETRANS; retransmissions++) {
        _set_up(&_ops_csma_ca, &_hooks_read_ack);
        /* the ACK arrives after the initial transmission and all retransmissions */
        _send(true, retransmissions + 1);

        TEST_ASSERT_EQUAL_INT(TX_STATUS_SUCCESS, _upper_layer.tx_done_status);
        TEST_ASSERT_EQUAL_INT(TX_STATUS_SUCCESS, _upper_layer.tx_done_info.status);
        TEST_ASSERT_EQUAL_INT(retransmissions + 1, _radio_stats.transmit_calls);
        TEST_ASSERT_EQUAL_INT(retransmissions, _upper_layer.tx_done_info.retrans);
        /* the ACK must cancel the timer */
        TEST_ASSERT(!_upper_layer.ack_timer_armed);
    }
}

/**
 * @brief A frame that does not request an ACK is sent once, without waiting for an ACK
 */
static void test_submac_retrans__no_ack_req(void)
{
    _set_up(&_ops_csma_ca, &_hooks_basic);
    _send(false, TEST_NO_ACK);

    TEST_ASSERT_EQUAL_INT(TX_STATUS_SUCCESS, _upper_layer.tx_done_status);
    TEST_ASSERT_EQUAL_INT(TX_STATUS_SUCCESS, _upper_layer.tx_done_info.status);
    TEST_ASSERT_EQUAL_INT(1, _radio_stats.transmit_calls);
    TEST_ASSERT_EQUAL_INT(0, _upper_layer.ack_timer_set_calls);
    TEST_ASSERT_EQUAL_INT(0, _upper_layer.tx_done_info.retrans);
}

/**
 * @brief The SubMAC leaves retransmissions to a radio that supports them but the radio doesn't
 *        report the number of retransmissions
 */
static void test_submac_retrans__by_radio_no_info(void)
{
    _set_up(&_ops_frame_retrans, &_hooks_no_ack);
    /* the SubMAC must configure the radio accordingly */
    TEST_ASSERT_EQUAL_INT(TEST_MAX_RETRANS, _radio_stats.frame_retrans);

    _send(true, TEST_NO_ACK);

    TEST_ASSERT_EQUAL_INT(TX_STATUS_NO_ACK, _upper_layer.tx_done_status);
    TEST_ASSERT_EQUAL_INT(TX_STATUS_NO_ACK, _upper_layer.tx_done_info.status);
    /* SubMAC calls the HAL only once and the HAL handles the retransmissions by itself */
    TEST_ASSERT_EQUAL_INT(1, _radio_stats.transmit_calls);
    TEST_ASSERT_EQUAL_INT(0, _upper_layer.ack_timer_set_calls);
    /* the radio does not support reporting the number, so it must be unknown */
    TEST_ASSERT_EQUAL_INT(-1, _upper_layer.tx_done_info.retrans);
}

/**
 * @brief The SubMAC leaves retransmissions to a radio that supports them and also reports
 *        the number of retransmissions
 */
static void test_submac_retrans__by_radio_info(void)
{
    _set_up(&_ops_frame_retrans_info, &_hooks_no_ack);
    _send(true, TEST_NO_ACK);

    TEST_ASSERT_EQUAL_INT(TX_STATUS_NO_ACK, _upper_layer.tx_done_status);
    TEST_ASSERT_EQUAL_INT(TX_STATUS_NO_ACK, _upper_layer.tx_done_info.status);
    /* SubMAC calls the HAL only once and the HAL handles the retransmissions by itself */
    TEST_ASSERT_EQUAL_INT(1, _radio_stats.transmit_calls);
    TEST_ASSERT_EQUAL_INT(0, _upper_layer.ack_timer_set_calls);
    /* the number is the one reported by the radio */
    TEST_ASSERT_EQUAL_INT(TEST_MAX_RETRANS, _upper_layer.tx_done_info.retrans);
}

static Test *tests_ieee802154_submac_tests(void)
{
    EMB_UNIT_TESTFIXTURES(fixtures) {
        new_TestFixture(test_submac_retrans__no_ack),
        new_TestFixture(test_submac_retrans__ack_after_n_retransmissions),
        new_TestFixture(test_submac_retrans__no_ack_req),
        new_TestFixture(test_submac_retrans__by_radio_no_info),
        new_TestFixture(test_submac_retrans__by_radio_info),
    };

    EMB_UNIT_TESTCALLER(ieee802154_submac_tests, NULL, NULL, fixtures);

    return (Test *)&ieee802154_submac_tests;
}

void tests_ieee802154_submac(void)
{
    TESTS_RUN(tests_ieee802154_submac_tests());
}
/** @} */
