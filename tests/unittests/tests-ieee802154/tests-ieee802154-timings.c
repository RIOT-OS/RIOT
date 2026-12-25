/*
 * SPDX-FileCopyrightText: 2026 HAW Hamburg
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#include <stdint.h>

#include "embUnit.h"

#include "net/ieee802154.h"
#include "net/ieee802154/radio.h"
#include "net/ieee802154_timings.h"

#include "tests-ieee802154.h"

/* all expected values in microseconds */
static void _check_timings(const ieee802154_phy_conf_t *conf,
                           uint32_t symbol, uint32_t turnaround, uint32_t cca,
                           uint32_t unit_backoff, uint32_t ack_wait)
{
    TEST_ASSERT_EQUAL_INT(symbol, ieee802154_get_symbol_duration(conf));
    TEST_ASSERT_EQUAL_INT(turnaround, ieee802154_get_turnaround_time(conf));
    TEST_ASSERT_EQUAL_INT(cca, ieee802154_get_cca_time(conf));
    TEST_ASSERT_EQUAL_INT(unit_backoff, ieee802154_calculate_unit_backoff_period(conf));
    TEST_ASSERT_EQUAL_INT(ack_wait, ieee802154_calculate_ack_wait_duration(conf));
}

static void test_ieee802154_timings_oqpsk_2450(void)
{
    ieee802154_phy_conf_t conf = { .phy_mode = IEEE802154_PHY_OQPSK, .channel = 11 };

    _check_timings(&conf, 16, 192, 128, 320, 864);
}

static void test_ieee802154_timings_oqpsk_915(void)
{
    ieee802154_phy_conf_t conf = { .phy_mode = IEEE802154_PHY_OQPSK, .channel = 1 };

    _check_timings(&conf, 16, 192, 128, 320, 864);
}

static void test_ieee802154_timings_oqpsk_868(void)
{
    ieee802154_phy_conf_t conf = { .phy_mode = IEEE802154_PHY_OQPSK, .channel = 0 };

    _check_timings(&conf, 40, 480, 320, 800, 2160);
}

static void test_ieee802154_timings_bpsk_915(void)
{
    ieee802154_phy_conf_t conf = { .phy_mode = IEEE802154_PHY_BPSK, .channel = 1 };

    _check_timings(&conf, 25, 300, 200, 500, 3000);
}

static void test_ieee802154_timings_bpsk_868(void)
{
    ieee802154_phy_conf_t conf = { .phy_mode = IEEE802154_PHY_BPSK, .channel = 0 };

    _check_timings(&conf, 50, 600, 400, 1000, 6000);
}

static void test_ieee802154_timings_sun_fsk_50k(void)
{
    ieee802154_mr_fsk_conf_t conf = { .super.phy_mode = IEEE802154_PHY_MR_FSK,
                                      .srate = IEEE802154_MR_FSK_SRATE_50K };

    /* 19.1: MAC/PHY timing parameters use the symbol period of
     * operating mode #1 (50 ksymbol/s -> 20 us), independent of the
     * current symbol rate:
     * aTurnaroundTime = 1 ms,
     * aCcaTime = 8 * 20 us = 160 us,
     * aUnitBackoffPeriod = 1160 us
     *
     * The ACK itself is transmitted with the current symbol rate:
     * SHR (8 octets default preamble + 2 octets SFD = 80 symbols)
     * + PHR (2 octets) + PSDU (5 octets),
     * each part rounded up to whole us
     *
     * 20 us/symbol: ACK airtime 1600 + 320 + 800 us */
    _check_timings((ieee802154_phy_conf_t *)&conf, 20, 1000, 160, 1160, 4880);
}

static void test_ieee802154_timings_sun_fsk_100k(void)
{
    ieee802154_mr_fsk_conf_t conf = { .super.phy_mode = IEEE802154_PHY_MR_FSK,
                                      .srate = IEEE802154_MR_FSK_SRATE_100K };

    /* 10 us/symbol: ACK airtime 800 + 160 + 400 us */
    _check_timings((ieee802154_phy_conf_t *)&conf, 20, 1000, 160, 1160, 3520);
}

static void test_ieee802154_timings_sun_fsk_150k(void)
{
    ieee802154_mr_fsk_conf_t conf = { .super.phy_mode = IEEE802154_PHY_MR_FSK,
                                      .srate = IEEE802154_MR_FSK_SRATE_150K };

    /* 6.67 us/symbol: ACK airtime 534 + 107 + 267 us */
    _check_timings((ieee802154_phy_conf_t *)&conf, 20, 1000, 160, 1160, 3068);
}

static void test_ieee802154_timings_sun_fsk_200k(void)
{
    ieee802154_mr_fsk_conf_t conf = { .super.phy_mode = IEEE802154_PHY_MR_FSK,
                                      .srate = IEEE802154_MR_FSK_SRATE_200K };

    /* 5 us/symbol: ACK airtime 400 + 80 + 200 us */
    _check_timings((ieee802154_phy_conf_t *)&conf, 20, 1000, 160, 1160, 2840);
}

static void test_ieee802154_timings_sun_fsk_300k(void)
{
    ieee802154_mr_fsk_conf_t conf = { .super.phy_mode = IEEE802154_PHY_MR_FSK,
                                      .srate = IEEE802154_MR_FSK_SRATE_300K };

    /* 3.33 us/symbol: ACK airtime 267 + 54 + 134 us */
    _check_timings((ieee802154_phy_conf_t *)&conf, 20, 1000, 160, 1160, 2615);
}

static void test_ieee802154_timings_sun_fsk_400k(void)
{
    ieee802154_mr_fsk_conf_t conf = { .super.phy_mode = IEEE802154_PHY_MR_FSK,
                                      .srate = IEEE802154_MR_FSK_SRATE_400K };

    /* 2.5 us/symbol: ACK airtime 200 + 40 + 100 us */
    _check_timings((ieee802154_phy_conf_t *)&conf, 20, 1000, 160, 1160, 2500);
}

static void test_ieee802154_timings_sun_fsk_4fsk(void)
{
    ieee802154_mr_fsk_conf_t conf = { .super.phy_mode = IEEE802154_PHY_MR_FSK,
                                      .srate = IEEE802154_MR_FSK_SRATE_150K,
                                      .mod_ord = 4 };

    /* 2 bits per symbol: PHR + PSDU take half the symbols, SHR unchanged
     * ACK airtime 534 + 54 + 134 us */
    _check_timings((ieee802154_phy_conf_t *)&conf, 20, 1000, 160, 1160, 2882);
}

static void test_ieee802154_timings_sun_fsk_fec(void)
{
    ieee802154_mr_fsk_conf_t conf = { .super.phy_mode = IEEE802154_PHY_MR_FSK,
                                      .srate = IEEE802154_MR_FSK_SRATE_150K,
                                      .fec = IEEE802154_FEC_NRNSC };

    /* FEC: PHR + PSDU take twice the symbols, SHR unchanged
     * ACK airtime 534 + 214 + 534 us */
    _check_timings((ieee802154_phy_conf_t *)&conf, 20, 1000, 160, 1160, 3442);
}

Test *tests_ieee802154_timings_tests(void)
{
    EMB_UNIT_TESTFIXTURES(fixtures) {
        new_TestFixture(test_ieee802154_timings_oqpsk_2450),
        new_TestFixture(test_ieee802154_timings_oqpsk_915),
        new_TestFixture(test_ieee802154_timings_oqpsk_868),
        new_TestFixture(test_ieee802154_timings_bpsk_915),
        new_TestFixture(test_ieee802154_timings_bpsk_868),
        new_TestFixture(test_ieee802154_timings_sun_fsk_50k),
        new_TestFixture(test_ieee802154_timings_sun_fsk_100k),
        new_TestFixture(test_ieee802154_timings_sun_fsk_150k),
        new_TestFixture(test_ieee802154_timings_sun_fsk_200k),
        new_TestFixture(test_ieee802154_timings_sun_fsk_300k),
        new_TestFixture(test_ieee802154_timings_sun_fsk_400k),
        new_TestFixture(test_ieee802154_timings_sun_fsk_4fsk),
        new_TestFixture(test_ieee802154_timings_sun_fsk_fec),
    };

    EMB_UNIT_TESTCALLER(ieee802154_timings_tests, NULL, NULL, fixtures);

    return (Test *)&ieee802154_timings_tests;
}
