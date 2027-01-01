/*
 * SPDX-FileCopyrightText: 2021 ML!PA Consulting GmbH
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @{
 *
 * @file
 */
#include <stdint.h>
#include <string.h>
#include "embUnit.h"

#include "chunked_ringbuffer.h"

static void test_crb_add_and_consume(void)
{
    size_t len;
    uint8_t buffer[16];
    char buf_out[6];
    chunk_ringbuf_t cb;

    crb_init(&cb, buffer, sizeof(buffer));

    /* add a chunk but don't finish it */
    crb_start_chunk(&cb);
    crb_add_byte(&cb, 1);
    crb_add_byte(&cb, 2);
    crb_add_byte(&cb, 3);

    /* unfinished chunk should be silently discarded */
    TEST_ASSERT(crb_add_chunk(&cb, "one", 4));
    TEST_ASSERT(crb_add_chunk(&cb, "two", 4));
    TEST_ASSERT(crb_add_chunk(&cb, "three", 6));

    TEST_ASSERT(crb_get_chunk_size(&cb, &len));
    TEST_ASSERT_EQUAL_INT(4, len);
    TEST_ASSERT(crb_consume_chunk(&cb, buf_out, sizeof(buf_out)));
    TEST_ASSERT_EQUAL_STRING("one", buf_out);

    TEST_ASSERT(crb_get_chunk_size(&cb, &len));
    TEST_ASSERT_EQUAL_INT(4, len);
    TEST_ASSERT(crb_consume_chunk(&cb, buf_out, sizeof(buf_out)));
    TEST_ASSERT_EQUAL_STRING("two", buf_out);

    TEST_ASSERT(crb_add_chunk(&cb, "four", 5));

    TEST_ASSERT(crb_get_chunk_size(&cb, &len));
    TEST_ASSERT_EQUAL_INT(6, len);
    TEST_ASSERT(crb_consume_chunk(&cb, buf_out, sizeof(buf_out)));
    TEST_ASSERT_EQUAL_STRING("three", buf_out);

    TEST_ASSERT(crb_add_chunk(&cb, "five", 5));
    TEST_ASSERT(crb_add_chunk(&cb, "six", 4));

    TEST_ASSERT(crb_get_chunk_size(&cb, &len));
    TEST_ASSERT_EQUAL_INT(5, len);
    TEST_ASSERT(crb_consume_chunk(&cb, buf_out, sizeof(buf_out)));
    TEST_ASSERT_EQUAL_STRING("four", buf_out);

    TEST_ASSERT(crb_get_chunk_size(&cb, &len));
    TEST_ASSERT_EQUAL_INT(5, len);
    TEST_ASSERT(crb_consume_chunk(&cb, buf_out, sizeof(buf_out)));
    TEST_ASSERT_EQUAL_STRING("five", buf_out);

    TEST_ASSERT(crb_get_chunk_size(&cb, &len));
    TEST_ASSERT_EQUAL_INT(4, len);
    TEST_ASSERT(crb_consume_chunk(&cb, buf_out, sizeof(buf_out)));
    TEST_ASSERT_EQUAL_STRING("six", buf_out);
}

static void test_crb_add_while_consume(void)
{
    size_t len;
    uint8_t buffer[16];
    char buf_out[12];
    chunk_ringbuf_t cb;

    crb_init(&cb, buffer, sizeof(buffer));

    TEST_ASSERT(crb_add_chunk(&cb, "one", 4));

    TEST_ASSERT(crb_start_chunk(&cb));
    TEST_ASSERT(crb_add_bytes(&cb, "Hello", 5));

    TEST_ASSERT(crb_get_chunk_size(&cb, &len));
    TEST_ASSERT_EQUAL_INT(4, len);
    TEST_ASSERT(crb_consume_chunk(&cb, buf_out, sizeof(buf_out)));
    TEST_ASSERT_EQUAL_STRING("one", buf_out);

    TEST_ASSERT(!crb_get_chunk_size(&cb, &len));
    TEST_ASSERT(!crb_consume_chunk(&cb, buf_out, sizeof(buf_out)));

    TEST_ASSERT(crb_add_bytes(&cb, "World", 6));
    TEST_ASSERT(crb_end_chunk(&cb, true));

    TEST_ASSERT(crb_get_chunk_size(&cb, &len));
    TEST_ASSERT_EQUAL_INT(11, len);

    TEST_ASSERT(crb_peek_bytes(&cb, buf_out, 5, 6));
    TEST_ASSERT_EQUAL_STRING("World", buf_out);

    TEST_ASSERT(crb_consume_chunk(&cb, buf_out, sizeof(buf_out)));
    TEST_ASSERT_EQUAL_STRING("HelloWorld", buf_out);
}

static void test_crb_peek_wrap_and_overflow(void)
{
    uint8_t buffer[8];
    uint8_t out[6];
    chunk_ringbuf_t cb;

    crb_init(&cb, buffer, sizeof(buffer));

    /* Advance cursor to buffer[6] so the next 6-byte chunk wraps around:
     * buffer[6..7] = "AB", buffer[0..3] = "CDEF".
     */
    TEST_ASSERT(crb_add_chunk(&cb, "012345", 6));
    TEST_ASSERT(crb_consume_chunk(&cb, out, sizeof(out)));

    TEST_ASSERT(crb_add_chunk(&cb, "ABCDEF", 6));

    /* Peek entirely past the wrap point (offset >= bytes to buffer_end) */
    memset(out, 0, sizeof(out));
    TEST_ASSERT(crb_peek_bytes(&cb, out, 2, 4));
    TEST_ASSERT_EQUAL_INT(0, memcmp(out, "CDEF", 4));

    memset(out, 0, sizeof(out));
    TEST_ASSERT(crb_peek_bytes(&cb, out, 3, 3));
    TEST_ASSERT_EQUAL_INT(0, memcmp(out, "DEF", 3));

    /* Peek straddling the wrap boundary */
    memset(out, 0, sizeof(out));
    TEST_ASSERT(crb_peek_bytes(&cb, out, 1, 3));
    TEST_ASSERT_EQUAL_INT(0, memcmp(out, "BCD", 3));

    /* Peek exact end before wrap */
    memset(out, 0, sizeof(out));
    TEST_ASSERT(crb_peek_bytes(&cb, out, 0, 2));
    TEST_ASSERT_EQUAL_INT(0, memcmp(out, "AB", 2));

    /* Reject offset + len size_t wraparound */
    TEST_ASSERT(!crb_peek_bytes(&cb, out, 2, SIZE_MAX - 1));
    TEST_ASSERT(!crb_peek_bytes(&cb, out, SIZE_MAX - 1, 2));
}

static Test *chunked_ringbuffer_tests(void)
{
    EMB_UNIT_TESTFIXTURES(fixtures) {
        new_TestFixture(test_crb_add_and_consume),
        new_TestFixture(test_crb_add_while_consume),
        new_TestFixture(test_crb_peek_wrap_and_overflow),
    };

    EMB_UNIT_TESTCALLER(crb_tests, NULL, NULL, fixtures);

    return (Test *)&crb_tests;
}

void tests_chunked_ringbuffer(void)
{
    TESTS_RUN(chunked_ringbuffer_tests());
}
/** @} */
