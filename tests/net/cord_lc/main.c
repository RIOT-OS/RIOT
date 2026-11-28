/*
 * SPDX-FileCopyrightText: 2026 Varun Niraj Agarwal
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @{
 *
 * @file
 * @brief       Tests how cord_lc_raw() handles lookup responses
 *
 * The lookup is sent over the loopback address to a mock lookup resource.
 *
 * @author      Varun Niraj Agarwal <22291627+VarunAgarwalOfficial@users.noreply.github.com>
 */

#include <string.h>

#include "embUnit.h"
#include "net/cord/lc.h"
#include "net/gcoap.h"
#include "net/ipv6/addr.h"

#define LOOKIF          "/resource-lookup/"
#define FILL            (0xa5)

static unsigned _resp_format;
static const char *_resp_payload;

/* the bytes after `buf` catch writes past the end of the result buffer */
static struct {
    char buf[16];
    char guard[64];
} _result;

static ssize_t _lookup_handler(coap_pkt_t *pdu, uint8_t *buf, size_t len,
                               coap_request_ctx_t *ctx)
{
    (void)ctx;
    size_t payload_len = strlen(_resp_payload);

    gcoap_resp_init(pdu, buf, len, COAP_CODE_CONTENT);
    coap_opt_add_format(pdu, _resp_format);
    ssize_t resp_len = coap_opt_finish(pdu, (payload_len > 0)
                                            ? COAP_OPT_FINISH_PAYLOAD
                                            : COAP_OPT_FINISH_NONE);
    if (pdu->payload_len < payload_len) {
        return gcoap_response(pdu, buf, len, COAP_CODE_INTERNAL_SERVER_ERROR);
    }
    memcpy(pdu->payload, _resp_payload, payload_len);
    return resp_len + payload_len;
}

static const coap_resource_t _resources[] = {
    { LOOKIF, COAP_GET, _lookup_handler, NULL },
};

static gcoap_listener_t _listener = {
    .resources = _resources,
    .resources_len = ARRAY_SIZE(_resources),
};

static ssize_t _lookup(unsigned format, const char *payload)
{
    sock_udp_ep_t remote = {
        .family = AF_INET6,
        .netif = SOCK_ADDR_ANY_NETIF,
        .port = CONFIG_GCOAP_PORT,
    };
    cord_lc_rd_t rd = {
        .remote = &remote,
        .res_lookif = LOOKIF,
    };

    memcpy(remote.addr.ipv6, &ipv6_addr_loopback, sizeof(remote.addr.ipv6));
    _resp_format = format;
    _resp_payload = payload;
    memset(&_result, FILL, sizeof(_result));
    return cord_lc_raw(&rd, COAP_FORMAT_LINK, CORD_LC_RES, NULL,
                       _result.buf, sizeof(_result.buf));
}

static void _assert_untouched(void)
{
    for (unsigned i = 0; i < sizeof(_result); i++) {
        TEST_ASSERT_EQUAL_INT(FILL, ((uint8_t *)&_result)[i]);
    }
}

static void test_cord_lc_raw__success(void)
{
    TEST_ASSERT_EQUAL_INT(4, _lookup(COAP_FORMAT_LINK, "</a>"));
    TEST_ASSERT_EQUAL_STRING("</a>", _result.buf);
    for (unsigned i = 0; i < sizeof(_result.guard); i++) {
        TEST_ASSERT_EQUAL_INT(FILL, (uint8_t)_result.guard[i]);
    }
}

static void test_cord_lc_raw__wrong_format(void)
{
    TEST_ASSERT_EQUAL_INT(CORD_LC_ERR, _lookup(COAP_FORMAT_TEXT, "</a>"));
    _assert_untouched();
}

static void test_cord_lc_raw__empty(void)
{
    TEST_ASSERT_EQUAL_INT(CORD_LC_NORSC, _lookup(COAP_FORMAT_LINK, ""));
    _assert_untouched();
}

static void test_cord_lc_raw__overflow(void)
{
    /* 16 bytes do not fit, as one byte is kept for the terminating zero */
    TEST_ASSERT_EQUAL_INT(CORD_LC_OVERFLOW,
                          _lookup(COAP_FORMAT_LINK, "</a>;rt=\"sensor\""));
    _assert_untouched();
    TEST_ASSERT_EQUAL_INT(CORD_LC_OVERFLOW,
                          _lookup(COAP_FORMAT_LINK, "</sensors/temp>;rt=\"temperature\""));
    _assert_untouched();
}

static Test *tests_cord_lc(void)
{
    EMB_UNIT_TESTFIXTURES(fixtures) {
        new_TestFixture(test_cord_lc_raw__success),
        new_TestFixture(test_cord_lc_raw__wrong_format),
        new_TestFixture(test_cord_lc_raw__empty),
        new_TestFixture(test_cord_lc_raw__overflow),
    };

    EMB_UNIT_TESTCALLER(cord_lc_tests, NULL, NULL, fixtures);
    return (Test *)&cord_lc_tests;
}

int main(void)
{
    gcoap_register_listener(&_listener);

    TESTS_START();
    TESTS_RUN(tests_cord_lc());
    TESTS_END();

    return 0;
}

/** @} */
