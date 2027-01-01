/*
 * SPDX-FileCopyrightText: 2026 Stepan Konoplev
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @addtogroup  unittests
 * @{
 *
 * @file
 * @brief Mock of the IEEE 802.15.4 Radio HAL
 *
 * Every operation succeeds by default. The user changes the behavior of single
 * operations by providing them in @ref radio_mock_t::hooks.
 *
 * Output parameters are only written by the hooks. To transmit frames, the user
 * has to provide `confirm_op`, as the TX info is uninitialized otherwise.
 *
 * @author Stepan Konoplev <stepan_konoplev@gmx.de>
 */

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>

#include "bitarithm.h"
#include "net/ieee802154/radio.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief State of a mocked radio
 */
typedef struct {
    /**
     * @brief Operations that replace the default behavior
     *
     * May be NULL, as may be any of its members. The `caps` member is ignored,
     * see @ref RADIO_MOCK_OPS.
     */
    const ieee802154_radio_ops_t *hooks;
    /**
     * @brief Pending events, bit n is set if the @ref ieee802154_trx_ev_t with value n is pending
     *
     * See @ref radio_mock_indicate and @ref radio_mock_process_event.
     */
    unsigned pending_events;
} radio_mock_t;

/**
 * @brief Initializer for the @ref ieee802154_radio_ops_t of a mocked radio
 *
 * @param[in] _caps capabilities (@ref ieee802154_rf_caps_t) of the radio
 */
#define RADIO_MOCK_OPS(_caps) { \
            .caps = (_caps), \
            .write = radio_mock_write, \
            .len = radio_mock_len, \
            .read = radio_mock_read, \
            .peek = radio_mock_peek, \
            .off = radio_mock_off, \
            .request_on = radio_mock_request_on, \
            .confirm_on = radio_mock_confirm_on, \
            .request_op = radio_mock_request_op, \
            .confirm_op = radio_mock_confirm_op, \
            .set_cca_threshold = radio_mock_set_cca_threshold, \
            .set_cca_mode = radio_mock_set_cca_mode, \
            .config_phy = radio_mock_config_phy, \
            .set_frame_retrans = radio_mock_set_frame_retrans, \
            .set_csma_params = radio_mock_set_csma_params, \
            .set_frame_filter_mode = radio_mock_set_frame_filter_mode, \
            .get_frame_filter_mode = radio_mock_get_frame_filter_mode, \
            .config_addr_filter = radio_mock_config_addr_filter, \
            .config_src_addr_match = radio_mock_config_src_addr_match, \
}

/**
 * @brief Mark a radio event as pending, like an interrupt flag of a real radio
 *
 * The event is delivered by @ref radio_mock_process_event. Indicating an event that is
 * already pending has no effect.
 *
 * @param[in] hal mocked radio
 * @param[in] ev  event to indicate
 */
static inline void radio_mock_indicate(ieee802154_dev_t *hal, ieee802154_trx_ev_t ev)
{
    radio_mock_t *mock = hal->priv;

    mock->pending_events |= 1U << ev;
}

/**
 * @brief Deliver one pending radio event via ieee802154_dev_t::cb
 *
 * If multiple events are pending, they are delivered in the order of
 * @ref ieee802154_trx_ev_t and not in the order in which they were indicated.
 *
 * @param[in] hal mocked radio
 *
 * @retval true   an event was delivered
 * @retval false  no event was pending
 */
static inline bool radio_mock_process_event(ieee802154_dev_t *hal)
{
    radio_mock_t *mock = hal->priv;

    if (!mock->pending_events) {
        return false;
    }

    ieee802154_trx_ev_t ev = (ieee802154_trx_ev_t)bitarithm_lsb(mock->pending_events);

    /* the callback may cause new events, so clear the flag first */
    mock->pending_events &= ~(1U << ev);
    hal->cb(hal, ev);
    return true;
}

/**
 * @name Mocked HAL operations, see @ref ieee802154_radio_ops_t
 * @{
 */
static inline int radio_mock_write(ieee802154_dev_t *hal, const iolist_t *psdu)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->write) {
        return mock->hooks->write(hal, psdu);
    }
    return 0;
}

static inline int radio_mock_len(ieee802154_dev_t *hal)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->len) {
        return mock->hooks->len(hal);
    }
    return 0;
}

static inline int radio_mock_read(ieee802154_dev_t *hal, void *buf, size_t size,
                                  ieee802154_rx_info_t *info)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->read) {
        return mock->hooks->read(hal, buf, size, info);
    }
    return 0;
}

static inline int radio_mock_peek(ieee802154_dev_t *hal, void *buf, size_t offset, size_t size)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->peek) {
        return mock->hooks->peek(hal, buf, offset, size);
    }
    return 0;
}

static inline int radio_mock_off(ieee802154_dev_t *hal)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->off) {
        return mock->hooks->off(hal);
    }
    return 0;
}

static inline int radio_mock_request_on(ieee802154_dev_t *hal)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->request_on) {
        return mock->hooks->request_on(hal);
    }
    return 0;
}

static inline int radio_mock_confirm_on(ieee802154_dev_t *hal)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->confirm_on) {
        return mock->hooks->confirm_on(hal);
    }
    return 0;
}

static inline int radio_mock_request_op(ieee802154_dev_t *hal, ieee802154_hal_op_t op, void *ctx)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->request_op) {
        return mock->hooks->request_op(hal, op, ctx);
    }
    return 0;
}

static inline int radio_mock_confirm_op(ieee802154_dev_t *hal, ieee802154_hal_op_t op, void *ctx)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->confirm_op) {
        return mock->hooks->confirm_op(hal, op, ctx);
    }
    return 0;
}

static inline int radio_mock_set_cca_threshold(ieee802154_dev_t *hal, int8_t threshold)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->set_cca_threshold) {
        return mock->hooks->set_cca_threshold(hal, threshold);
    }
    return 0;
}

static inline int radio_mock_set_cca_mode(ieee802154_dev_t *hal, ieee802154_cca_mode_t mode)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->set_cca_mode) {
        return mock->hooks->set_cca_mode(hal, mode);
    }
    return 0;
}

static inline int radio_mock_config_phy(ieee802154_dev_t *hal, const ieee802154_phy_conf_t *conf)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->config_phy) {
        return mock->hooks->config_phy(hal, conf);
    }
    return 0;
}

static inline int radio_mock_set_frame_retrans(ieee802154_dev_t *hal, uint8_t retrans)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->set_frame_retrans) {
        return mock->hooks->set_frame_retrans(hal, retrans);
    }
    return 0;
}

static inline int radio_mock_set_csma_params(ieee802154_dev_t *hal, const ieee802154_csma_be_t *bd,
                                             int8_t retries)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->set_csma_params) {
        return mock->hooks->set_csma_params(hal, bd, retries);
    }
    return 0;
}

static inline int radio_mock_set_frame_filter_mode(ieee802154_dev_t *hal,
                                                   ieee802154_filter_mode_t mode)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->set_frame_filter_mode) {
        return mock->hooks->set_frame_filter_mode(hal, mode);
    }
    return 0;
}

static inline int radio_mock_get_frame_filter_mode(ieee802154_dev_t *hal,
                                                   ieee802154_filter_mode_t *mode)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->get_frame_filter_mode) {
        return mock->hooks->get_frame_filter_mode(hal, mode);
    }
    return -ENOTSUP;
}

static inline int radio_mock_config_addr_filter(ieee802154_dev_t *hal, ieee802154_af_cmd_t cmd,
                                                const void *value)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->config_addr_filter) {
        return mock->hooks->config_addr_filter(hal, cmd, value);
    }
    return 0;
}

static inline int radio_mock_config_src_addr_match(ieee802154_dev_t *hal,
                                                   ieee802154_src_match_t cmd, const void *value)
{
    radio_mock_t *mock = hal->priv;

    if (mock->hooks && mock->hooks->config_src_addr_match) {
        return mock->hooks->config_src_addr_match(hal, cmd, value);
    }
    return 0;
}
/** @} */

#ifdef __cplusplus
}
#endif

/** @} */
