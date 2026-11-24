/*
 * SPDX-FileCopyrightText: 2020 Locha Inc
 * SPDX-FileCopyrightText: 2022 Francisco Acosta
 * SPDX-FileCopyrightText: 2026 luisan00
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @ingroup     cpu_cc26x2_cc13x2_rf
 * @{
 *
 * @file
 * @brief       CC13x2 sub-GHz IEEE 802.15.4g radio: operations of the radio HAL
 *
 * The document referred to as [TRM] is listed in
 * cc26x2_cc13x2_rf_settings.c.
 *
 * @author      Jean Pierre Dudey <jeandudey@hotmail.com>
 * @author      Francisco Acosta <fco.ja.ac@gmail.com>
 * @author      Luis A. Ruiz <luisan00@hotmail.com>
 *
 * @}
 */

#include <errno.h>
#include <string.h>

#include "byteorder.h"
#include "irq.h"
#include "kernel_defines.h"
#include "net/ieee802154/radio.h"
#include "periph/timer.h"
#include "random.h"
#include "ztimer.h"

#include "cc26x2_cc13x2_rf.h"
#include "cc26x2_cc13x2_rf_internal.h"
#include "cc26x2_cc13x2_rfc.h"

#define ENABLE_DEBUG 0
#include "debug.h"

/** The FCS is calculated by the radio */
#define ACK_PSDU_LEN        (IEEE802154_ACK_FRAME_LEN - IEEE802154_FCS_LEN)

/** Length of the 4-byte FCS (IEEE Std 802.15.4-2024, 7.2.11) */
#define FCS32_LEN           (4U)

#define MAC_TIMER_CHAN_IFS  (0U) /**< MAC timer channel of the interframe
                                      spacing */

/* The MAC timer counts microseconds */
#define CC26X2_CC13X2_RF_TIMER_FREQ          (1000000UL)

/**
 * @brief   Time without transmitting after a frame was sent, in microseconds
 *
 * IEEE Std 802.15.4-2024, 6.3.1: two frames of a device are separated by at
 * least max(macSifsPeriod, aTurnaroundTime) after a short frame and
 * max(macLifsPeriod, aTurnaroundTime) after a long one. For the SUN FSK PHY
 * in the bands of this driver the MAC symbol period is 20 us (Table 20-1),
 * so macSifsPeriod (12 symbols) is 240 us and macLifsPeriod (40 symbols) is
 * 800 us (11.1.4), and aTurnaroundTime is 1 ms (Table 12-1): both spaces are
 * 1 ms. The timer starts when the RF Core reports the end of the
 * transmission, so the space on the air is longer by the start-up time of
 * the next one.
 */
#define IFS_US              (1000U)

/**
 * @name    Range of the LQI
 *
 * The RF Core only reports the RSSI of a received frame in this mode, so the
 * LQI is taken from it, one of the methods of IEEE Std 802.15.4-2024, 11.2.7:
 * 0 and 255 stand for the weakest and the strongest signal, with the values
 * in between spread evenly, here 3.2 per dB.
 *
 * The limits are the ones TI's 15.4-Stack has for its own conversion
 * (`MAC_RADIO_RECEIVER_SENSITIVITY_DBM` and
 * `MAC_RADIO_RECEIVER_SATURATION_DBM` in `mac_radio_defs.h` of the SimpleLink
 * SDK). The upper one is also the maximum input level that the standard asks
 * of the SUN FSK PHY (20.6.12).
 * @{
 */
#define LQI_RSSI_MIN_DBM    (-100)
#define LQI_RSSI_MAX_DBM    (-20)
/** @} */

static const ieee802154_radio_ops_t cc26x2_cc13x2_rf_ops;
static ieee802154_dev_t *cc26x2_cc13x2_rf_hal;

typedef enum {
    STATE_IDLE,
    STATE_TX,
    STATE_RX,
} radio_state_t;

static volatile radio_state_t _state;

static struct {
    bool promisc;       /**< whether the device is in promiscuous mode */
    bool auto_ack;      /**< whether the radio sends ACKs automatically */
    volatile bool ifs;  /**< whether the interframe spacing after a frame of
                             ours is running */
} _cfg = {
    .promisc  = false,
    .auto_ack = !IS_ACTIVE(CONFIG_IEEE802154_AUTO_ACK_DISABLE),
    .ifs      = false,
};

/**
 * @brief CSMA-CA configuration @ref ieee802154_radio_ops::set_csma_params
 */
static struct {
    int8_t retries;
    uint8_t min_be;
    uint8_t max_be;
} _csma_conf = {
    .retries = CONFIG_IEEE802154_DEFAULT_CSMA_CA_RETRIES,
    .min_be = CONFIG_IEEE802154_DEFAULT_CSMA_CA_MIN_BE,
    .max_be = CONFIG_IEEE802154_DEFAULT_CSMA_CA_MAX_BE,
};

/** A transmission with CSMA-CA is under way, from the request until its result
 *  is known, see _csma_backoff() */
static volatile bool _csma_active;

/** The backoff is over, but the CCA has to wait for an ACK that is being
 *  sent or for the IFS */
static volatile bool _csma_due;

static uint8_t _csma_nb;    /**< NB of the algorithm: backoffs so far */
static uint8_t _csma_be;    /**< BE of the algorithm: backoff exponent */

static void _csma_timer_cb(void *arg);
static ztimer_t _csma_timer = { .callback = _csma_timer_cb };

static uint8_t _ack[ACK_PSDU_LEN];

/**
 * PHY configuration of the last setup that went well, see _config_phy(). Until
 * the first one it has the mode the radio starts in.
 */
static ieee802154_mr_fsk_conf_t _phy_conf = {
    .super = {
        .phy_mode = IEEE802154_PHY_MR_FSK,
        .channel = CC26X2_CC13X2_RF_CHAN_MIN,
        .pow = CONFIG_IEEE802154_DEFAULT_TXPOWER,
    },
    .srate = IEEE802154_MR_FSK_SRATE_200K,
    .mod_ord = 2,
    .mod_idx = 64, /* 1.0 */
    .fec = IEEE802154_FEC_NONE,
};

/** Addresses of the device, see _l2_filter() */
static network_uint16_t _short_addr;
static eui64_t _long_addr;
static uint16_t _pan_id;

typedef enum {
    CCA_RESULT_NONE,    /**< no result yet */
    CCA_RESULT_IDLE,    /**< the channel is clear */
    CCA_RESULT_BUSY,    /**< the channel is busy */
} cca_result_t;

static cca_result_t _cca_result;

/** CMD_PROP_CS was accepted by the RF Core and its end is awaited */
static volatile bool _cca_pending;

/**
 * A frame was indicated and the upper layer has not read it yet: the
 * reception is open, see radio.h, read(). Only one is open at a time; a
 * frame kept meanwhile is indicated by the next SET_RX.
 */
static volatile bool _rx_open;

/**
 * The frame of the open reception did not fit in the buffer of _read(). It
 * stays until it is read or discarded, or until RX is requested.
 */
static bool _rx_too_long;

typedef enum {
    TX_STATE_IDLE,         /**< Nothing is being transmitted */
    TX_STATE_TX,           /**< A frame of the upper layer is on its way:
                                its CCA, the frame or the wait for its ACK */
    TX_STATE_TX_ACK,       /**< The ACK of a received frame waits for its
                                start time or is being sent */
} tx_state_t;

static volatile tx_state_t _tx_state;

/** The frame whose ACK is due, see _ack_pending() */
static rfc_data_entry_general_t *_ack_entry;

/** Events for the upper layer that the RF_CPE0 interrupt has to deliver */
static volatile uint8_t _events;

/** The transmission in progress starts with the carrier sense command of
 *  the RF Core, see _tx_submit() */
static bool _tx_cca;

/** The frame of the transmission in progress is followed by the wait for its
 *  ACK, see cc26x2_cc13x2_rf_cmd_prop_rx_ack */
static bool _tx_wait_ack;

/** The frame given to _write() requests an ACK */
static bool _tx_ack_req;

/** Sequence number of the frame given to _write() */
static uint8_t _tx_seq;

/** Frame Pending field of the ACK of the last transmission */
static bool _tx_frame_pending;

/** The result of a transmission is known but not reported yet: a frame came
 *  instead of its ACK and is acknowledged first, see _tx_done() */
static volatile bool _tx_report;

/**
 * RX was asked to stop while a frame was coming in. It ends by itself after
 * the frame and is started again from the interrupt of the end of the
 * command, see _rx_stop_unless_receiving().
 */
static volatile bool _rx_stopping;

static void _rx_abort(void);
static int _rx_stop_unless_receiving(void);
static bool _ack_pending(void);
static void _ack_send(ieee802154_dev_t *dev, uint32_t start_time);
static void _csma_attempt(ieee802154_dev_t *dev);
static void _init(void);

static volatile int _tx_result = -EAGAIN;

static inline uint16_t _entry_len(const rfc_data_entry_general_t *entry)
{
    return byteorder_lebuftohs(&entry->data);
}

/* The PHR of a received frame follows the length of the entry */
static inline uint16_t _entry_phr(const rfc_data_entry_general_t *entry)
{
    return byteorder_lebuftohs(&entry->data + sizeof(uint16_t));
}

/* The PSDU of a received frame follows its PHR */
static inline const uint8_t *_entry_psdu(const rfc_data_entry_general_t *entry)
{
    return &entry->data + sizeof(uint16_t) + IEEE802154_PHY_MR_FSK_PHR_LEN;
}

/*
 * Length of the PSDU of a received frame without its FCS, or -EBADMSG if the
 * entry is malformed. The length of the entry counts the PHR, the PSDU
 * without FCS and the status ([TRM] 25.10.4.1), and it has to agree with the
 * Frame Length of the PHR, which counts the FCS, of 2 or 4 bytes as the FCS
 * Type says. A mode switch PHR has no PSDU after it.
 */
static int _entry_psdu_len(const rfc_data_entry_general_t *entry)
{
    uint16_t phr = _entry_phr(entry);
    int frame_len = phr & CC26X2_CC13X2_RF_PHR_FRAME_LEN_MASK;
    int fcs_len = (phr & CC26X2_CC13X2_RF_PHR_FCS_TYPE) ? IEEE802154_FCS_LEN : FCS32_LEN;
    int psdu_len = frame_len - fcs_len;

    if ((phr & CC26X2_CC13X2_RF_PHR_MODE_SWITCH) || (psdu_len <= 0) ||
        (_entry_len(entry) != (IEEE802154_PHY_MR_FSK_PHR_LEN + psdu_len +
                               CC26X2_CC13X2_RF_RX_STATUS_LEN))) {
        return -EBADMSG;
    }

    return psdu_len;
}

/* The RAT time stamp of a received frame follows the PSDU and the RSSI
 * byte, and it is not aligned ([TRM] 25.10.4.1) */
static uint32_t _entry_rx_time(const rfc_data_entry_general_t *entry,
                               int psdu_len)
{
    return byteorder_lebuftohl(_entry_psdu(entry) + psdu_len + sizeof(int8_t));
}

static inline bool _is_ack_frame(const uint8_t *psdu)
{
    return (psdu[0] & IEEE802154_FCF_TYPE_MASK) == IEEE802154_FCF_TYPE_ACK;
}

/* IEEE Std 802.15.4-2024, 7.3.1.2: a beacon of frame version 0 or 1 has no
 * destination address, and its source PAN ID follows the sequence number
 * whatever the PAN ID compression bit says */
static const uint8_t *_beacon_src_pan(const uint8_t *mhr)
{
    if (((mhr[1] & IEEE802154_FCF_VERS_MASK) <= IEEE802154_FCF_VERS_V1) &&
        ((mhr[1] & IEEE802154_FCF_DST_ADDR_MASK) == IEEE802154_FCF_DST_ADDR_VOID) &&
        ((mhr[1] & IEEE802154_FCF_SRC_ADDR_MASK) >= IEEE802154_FCF_SRC_ADDR_SHORT)) {
        return &mhr[3];
    }
    return ieee802154_get_src_pan_ptr(mhr);
}

/*
 * Whether a frame is for this device. A beacon passes if its source PAN ID
 * is the one of the device, and any beacon with a source PAN ID does while
 * the device has the broadcast PAN ID (IEEE Std 802.15.4-2024, 6.6.2). Any
 * frame passes if ieee802154_dst_filter() accepts it. The MAC header has to
 * be long enough to hold the addressing fields.
 */
static bool _l2_filter(const uint8_t *mhr)
{
    /* IEEE Std 802.15.4-2024, 6.6.2 e) */
    if ((mhr[0] & IEEE802154_FCF_TYPE_MASK) == IEEE802154_FCF_TYPE_BEACON) {
        static const uint8_t pan_bcast[] = IEEE802154_PANID_BCAST;
        const uint8_t *src_pan = _beacon_src_pan(mhr);

        if (src_pan &&
            ((memcmp(&_pan_id, src_pan, sizeof(_pan_id)) == 0) ||
             (memcmp(&_pan_id, pan_bcast, sizeof(_pan_id)) == 0))) {
            return true;
        }
    }

    return ieee802154_dst_filter(mhr, _pan_id, _short_addr, &_long_addr) == 0;
}

/* Whether a frame that passed _l2_filter() gets an ACK. Only data frames and
 * MAC commands that request it and are not broadcast do (IEEE Std
 * 802.15.4-2024, 6.6.2). Frame version 2 needs an enhanced ACK, which the
 * driver does not send. */
static bool _needs_ack(const uint8_t *mhr)
{
    uint8_t type = mhr[0] & IEEE802154_FCF_TYPE_MASK;
    uint8_t vers = mhr[1] & IEEE802154_FCF_VERS_MASK;

    if (!(mhr[0] & IEEE802154_FCF_ACK_REQ) || (vers > IEEE802154_FCF_VERS_V1)) {
        return false;
    }
    if ((type != IEEE802154_FCF_TYPE_DATA) &&
        (type != IEEE802154_FCF_TYPE_MACCMD)) {
        return false;
    }

    uint8_t dst[IEEE802154_LONG_ADDRESS_LEN];
    le_uint16_t dst_pan;
    int dst_len = ieee802154_get_dst(mhr, dst, &dst_pan);

    return (dst_len != IEEE802154_SHORT_ADDRESS_LEN) ||
           (memcmp(dst, ieee802154_addr_bcast, dst_len) != 0);
}

/* Whether an ACK frame is the one of the frame given to _write() */
static bool _is_tx_ack(const rfc_data_entry_general_t *entry)
{
    uint8_t psdu[ACK_PSDU_LEN];

    if (_entry_psdu_len(entry) != (int)ACK_PSDU_LEN) {
        return false;
    }
    cc26x2_cc13x2_rf_copy_psdu(psdu, _entry_psdu(entry), sizeof(psdu));
    if (!_is_ack_frame(psdu) || (psdu[2] != _tx_seq)) {
        return false;
    }
    _tx_frame_pending = psdu[0] & IEEE802154_FCF_FRAME_PEND;

    return true;
}

/*
 * Takes or drops a frame the RF Core has received.
 *
 * A frame that is taken is kept until the upper layer reads it. It is
 * indicated at once, or when the ACK that is due has been sent, see
 * _ack_done(), if the upper layer has the radio in RX and no other frame to
 * read. Otherwise it is indicated when the radio is set to RX again: a frame
 * can come in while the ACK of a frame of ours is awaited, when the upper
 * layer is in the middle of that transmission and cannot take it.
 *
 * With the radio in idle no ACK is sent and no frame is indicated: this one
 * came in just before, see _request_set_idle().
 */
static void _rx_entry(ieee802154_dev_t *dev, rfc_data_entry_general_t *entry)
{
    /* Reject malformed entries before accessing the MHR. */
    int psdu_len = _entry_psdu_len(entry);
    if (psdu_len < (int)IEEE802154_MIN_FRAME_LEN) {
        entry->status = RFC_DATA_ENTRY_PENDING;
        return;
    }

    /*
     * The PSDU is stored with the bit order of the RF Core and is left as
     * it is: _read() reverses it when the frame is fetched. The filter only
     * needs the MAC header, taken from a bit-reversed copy. A frame shorter
     * than a full header leaves the rest of the copy zeroed.
     */
    uint8_t psdu[IEEE802154_MAX_HDR_LEN] = { 0 };
    size_t mhr_len = (size_t)psdu_len;

    if (mhr_len > sizeof(psdu)) {
        mhr_len = sizeof(psdu);
    }
    cc26x2_cc13x2_rf_copy_psdu(psdu, _entry_psdu(entry), mhr_len);

    bool send_ack = false;

    if (!_cfg.promisc) {
        /* An ACK frame is not for the upper layer: the one of a frame of
         * ours is taken by the transmission, see _tx_done(). Anything else
         * goes through the address filter. */
        if (_is_ack_frame(psdu) || !_l2_filter(psdu)) {
            entry->status = RFC_DATA_ENTRY_PENDING;
            return;
        }
        send_ack = _cfg.auto_ack && _needs_ack(psdu);
    }

    /* Without room to keep it, or if its ACK cannot be sent, because the one
     * of another frame is still due or the radio is in idle, the frame is
     * dropped: its sender sends it again if it asked for one. */
    if ((send_ack && (_ack_pending() || (_state == STATE_IDLE))) ||
        !cc26x2_cc13x2_rf_rx_keep(entry)) {
        entry->status = RFC_DATA_ENTRY_PENDING;
        return;
    }

    if (send_ack) {
        /* the ACK carries the sequence number of the frame */
        _ack[2] = psdu[2];
        _ack_entry = entry;

        /* RX has to end before the ACK can be sent */
        _rx_abort();

        /* The RF Core starts the ACK AIFS after the frame. Until it has been
         * sent nothing else is started on the radio, see _ack_pending(). The
         * frame is indicated after its ACK. */
        uint16_t frame_len = _entry_phr(entry) & CC26X2_CC13X2_RF_PHR_FRAME_LEN_MASK;
        uint32_t rx_time = _entry_rx_time(entry, psdu_len);

        _ack_send(dev, cc26x2_cc13x2_rf_ack_start_time(rx_time, frame_len));
    }
    else if ((_state == STATE_RX) && !_rx_open && !_ack_pending()) {
        _rx_open = true;
        dev->cb(dev, IEEE802154_RADIO_INDICATION_RX_DONE);
    }
}

/*
 * Looks at the frames that have come in. What comes in while the ACK of a
 * frame of ours is awaited is looked at when the wait ends, see
 * _tx_ack_received().
 */
static void _handle_rx(ieee802154_dev_t *dev)
{
    rfc_data_entry_general_t *entry;

    while ((_tx_state != TX_STATE_TX) &&
           ((entry = cc26x2_cc13x2_rf_rx_next()) != NULL)) {
        _rx_entry(dev, entry);
    }
}

/*
 * Looks at what has come in while the ACK of a frame of ours was awaited, and
 * returns whether that ACK is there: the upper layer does not get it. Any
 * other frame is taken as usual, see _rx_entry().
 */
static bool _tx_ack_received(ieee802154_dev_t *dev)
{
    bool res = false;
    rfc_data_entry_general_t *entry;

    while ((entry = cc26x2_cc13x2_rf_rx_next()) != NULL) {
        if (_is_tx_ack(entry)) {
            res = true;
            entry->status = RFC_DATA_ENTRY_PENDING;
        }
        else {
            _rx_entry(dev, entry);
        }
    }

    return res;
}

static uint8_t _rssi_to_lqi(int8_t rssi)
{
    /* this also covers -128, "no RSSI is available" ([TRM] 25.3.3.2.3) */
    if (rssi <= LQI_RSSI_MIN_DBM) {
        return 0;
    }
    if (rssi >= LQI_RSSI_MAX_DBM) {
        return UINT8_MAX;
    }

    return ((rssi - LQI_RSSI_MIN_DBM) * UINT8_MAX) /
           (LQI_RSSI_MAX_DBM - LQI_RSSI_MIN_DBM);
}

/*
 * The IFS is a MAC rule (IEEE Std 802.15.4-2024, 6.3.1) that the SubMAC does
 * not follow yet, see https://github.com/RIOT-OS/RIOT/issues/23224: this
 * timer goes away once it does.
 */
static void _set_ifs_timer(void)
{
    _cfg.ifs = true;

    timer_set(CC26X2_CC13X2_RF_TIMER, MAC_TIMER_CHAN_IFS, IFS_US);
    timer_start(CC26X2_CC13X2_RF_TIMER);
}

/* Whether CMD_PROP_TX_ADV was submitted and its end is awaited */
static bool _tx_running(void)
{
    return _tx_state != TX_STATE_IDLE;
}

/*
 * Whether a received frame still has to be acknowledged. The ACK belongs to
 * the reception of the frame: from the end of the frame until the ACK has
 * been sent the radio is as busy as while the frame was coming in, although
 * RX is off, and nothing else may be started. The frame is indicated after
 * its ACK.
 */
static bool _ack_pending(void)
{
    return _tx_state == TX_STATE_TX_ACK;
}

/*
 * Whether the end of a transmission or of a CCA is awaited. LAST_COMMAND_DONE
 * is only disabled when nothing awaits it, also on paths where nothing can: an
 * operation that misses its interrupt never ends, and the radio stays deaf.
 */
static bool _op_pending(void)
{
    return _tx_running() || _cca_pending;
}

/* Whether the radio is in idle: it was asked for and nothing is under way */
static bool _is_idle(void)
{
    return (_state == STATE_IDLE) && !_op_pending();
}

/* the end of the operation that starts now raises LAST_COMMAND_DONE: the
 * flag of an earlier command is cleared first */
static inline void _last_cmd_irq_wait(void)
{
    RFC_DBELL_NONBUF->RFCPEIFG = ~CPE_IRQ_LAST_COMMAND_DONE;
    RFC_DBELL_NONBUF->RFCPEIEN |= CPE_IRQ_LAST_COMMAND_DONE;
}

/* LAST_COMMAND_DONE is disabled once nothing awaits it, see _op_pending() */
static inline void _last_cmd_irq_release(void)
{
    if (!_op_pending()) {
        RFC_DBELL_NONBUF->RFCPEIEN &= ~CPE_IRQ_LAST_COMMAND_DONE;
    }
}

/*
 * Puts RX back to what it has to be: on while it is wanted, because the upper
 * layer asked for it or because a transmission is in the backoff of CSMA-CA,
 * during which the radio listens, and off otherwise. Only one radio operation
 * command runs at a time: RX is not started while a transmission, an ACK or a
 * CCA is under way, it is restored when they end.
 */
static void _restore_rx(void)
{
    if ((_state != STATE_RX) && !_csma_active) {
        _rx_abort();
    }
    else if ((_tx_state == TX_STATE_IDLE) && !_cca_pending) {
        cc26x2_cc13x2_rf_rx_start();
    }
}

/* Stops RX at once. A frame that is being received is lost. */
static void _rx_abort(void)
{
    unsigned key = irq_disable();

    cc26x2_cc13x2_rf_rx_stop();
    if (_rx_stopping) {
        _rx_stopping = false;
        _last_cmd_irq_release();
    }

    irq_restore(key);
}

/*
 * The ACK of a received frame has ended, with `res` from
 * cc26x2_cc13x2_rf_tx_chain_state().
 *
 * If it was cut before its start time, the frame is dropped as if it had not
 * come, see _tx_abort(). Otherwise the ACK is out, or could not be sent, or
 * was cut on the air: the frame is indicated either way, its sender
 * retransmits if it misses the ACK. If the frame came while the ACK of a frame
 * of ours was awaited, the result of that transmission is reported now, and
 * the frame stays kept until the upper layer sets the radio to RX.
 */
static void _ack_done(ieee802154_dev_t *dev, int res)
{
    _tx_state = TX_STATE_IDLE;
    if (res == -ECANCELED) {
        cc26x2_cc13x2_rf_rx_release(_ack_entry);
    }
    _restore_rx();
    if (res == 0) {
        _set_ifs_timer();
    }
    if (_tx_report) {
        _tx_report = false;
        dev->cb(dev, IEEE802154_RADIO_CONFIRM_TX_DONE);
    }
    if ((_state == STATE_RX) && !_rx_open &&
        (cc26x2_cc13x2_rf_recv() != NULL)) {
        _rx_open = true;
        dev->cb(dev, IEEE802154_RADIO_INDICATION_RX_DONE);
    }
    /* a backoff that ended meanwhile; with the IFS it goes on when that
     * is over */
    if (_csma_due && !_cfg.ifs) {
        _csma_attempt(dev);
    }
}

/*
 * Submits the ACK of the frame in _ack_entry, which the RF Core starts by
 * itself at `start_time`, see cc26x2_cc13x2_rf_ack_start_time(). RX must have
 * ended.
 */
static void _ack_send(ieee802154_dev_t *dev, uint32_t start_time)
{
    iolist_t iolist = {
        .iol_next = NULL,
        .iol_base = _ack,
        .iol_len = ACK_PSDU_LEN,
    };

    /* the ACK frame has its own buffer: the frame of the upper layer may be
     * waiting for a retransmission in the other one */
    cc26x2_cc13x2_rf_write_ack(&iolist);

    /* an ACK is sent without CCA and is not acknowledged */
    _tx_cca = false;
    _tx_wait_ack = false;
    _tx_state = TX_STATE_TX_ACK;
    _last_cmd_irq_wait();

    if (cc26x2_cc13x2_rf_request_transmit_ack(start_time) != 0) {
        /* the ACK is lost, the frame is indicated all the same */
        DEBUG("[cc26x2_cc13x2_rf]: failed to transmit the ACK\n");
        _tx_state = TX_STATE_IDLE;
        _last_cmd_irq_release();
        _ack_done(dev, -EIO);
    }
}

/*
 * Submits the transmission of the frame of the upper layer, after a CCA if
 * `cca` is set.
 *
 * The CCA is the one of the receiver while it runs, see
 * cc26x2_cc13x2_rf_rx_cca(): on a busy channel RX is left alone, and so it
 * is while a frame is being received. This is how the RF Core does CSMA-CA
 * in its IEEE 802.15.4 mode. Only if the receiver is off the RF Core senses
 * the carrier with a command of its own before the frame.
 *
 * RX must have ended before anything is submitted, only one radio operation
 * command runs at a time.
 *
 * Returns 0 if the RF Core took the commands, 1 if the channel is busy or a
 * frame has just been received, and nothing was started, and a negative
 * errno on error.
 */
static int _tx_submit(bool cca)
{
    int res;

    _tx_cca = false;
    if (!cca) {
        _rx_abort();
    }
    else {
        res = cc26x2_cc13x2_rf_rx_cca();
        if ((res > 0) || (_rx_stop_unless_receiving() != 0)) {
            return 1;
        }
        if (cc26x2_cc13x2_rf_rx_next() != NULL) {
            /*
             * A frame has just come in and its interrupt is still to be
             * served: it may need its ACK now. A transmission would hold
             * that ACK back until the sender has given up and sent the
             * frame again.
             */
            _restore_rx();
            return 1;
        }
        /* without a running receiver: carrier sense before the frame */
        _tx_cca = (res < 0);
    }

    _tx_wait_ack = _tx_ack_req;
    _tx_state = TX_STATE_TX;
    _last_cmd_irq_wait();

    if ((res = cc26x2_cc13x2_rf_request_transmit(_tx_cca, _tx_wait_ack)) != 0) {
        DEBUG("[cc26x2_cc13x2_rf]: failed to transmit\n");
        _tx_state = TX_STATE_IDLE;
        _last_cmd_irq_release();
        _restore_rx();
    }

    return res;
}

/*
 * Unslotted CSMA-CA, IEEE Std 802.15.4-2024, 6.3.2.1 and Figure 6-2: wait a
 * random number of backoff periods from 0 to 2^BE - 1, then do a CCA. On a
 * clear channel the frame is sent. On a busy one NB and BE grow by one, BE
 * up to its maximum, and the next backoff starts, until NB is above the
 * number of retries: the transmission then ends with a busy medium.
 *
 * The radio listens during the backoff. The standard leaves that open, and
 * with the radio off two nodes that have frames for each other would both
 * send while the other one cannot hear. A frame that comes in is taken as
 * any other, see _rx_entry(): the upper layer gets it after this
 * transmission.
 */
static void _csma_backoff(void)
{
    uint32_t periods = random_uint32_range(0, 1UL << _csma_be);

    _csma_due = false;
    _restore_rx();
    ztimer_set(ZTIMER_USEC, &_csma_timer, periods * CC26X2_CC13X2_RF_BACKOFF_PERIOD_US);
}

/*
 * CSMA-CA is over and the frame was not sent, with `res` as the result.
 *
 * RX was on for the backoff and ends here: after a transmission the MAC
 * sublayer "shall request that the PHY enables or disables its receiver" (IEEE
 * Std 802.15.4-2024, 6.6.2), in RIOT with SET_RX and SET_IDLE. A frame that
 * comes in during the last CCA may be discarded (6.3.2.1).
 */
static void _csma_failed(ieee802154_dev_t *dev, int res)
{
    _csma_active = false;
    _restore_rx();
    _tx_result = res;
    dev->cb(dev, IEEE802154_RADIO_CONFIRM_TX_DONE);
}

/* The CCA found a busy channel, or a frame was coming in when it was due */
static void _csma_busy(ieee802154_dev_t *dev)
{
    if (++_csma_nb > _csma_conf.retries) {
        _csma_failed(dev, -EBUSY);
        return;
    }
    if (_csma_be < _csma_conf.max_be) {
        _csma_be++;
    }
    _csma_backoff();
}

/*
 * The backoff is over: CCA and, on a clear channel, the frame, see
 * cc26x2_cc13x2_rf_request_transmit(). While the ACK of a received frame is
 * due or on the air, and during an IFS, this waits: _ack_done() and the IFS
 * timer call it again.
 */
static void _csma_attempt(ieee802154_dev_t *dev)
{
    if ((_tx_state != TX_STATE_IDLE) || _cfg.ifs) {
        _csma_due = true;
        return;
    }
    _csma_due = false;

    int res = _tx_submit(true);

    if (res > 0) {
        _csma_busy(dev);
    }
    else if (res < 0) {
        _csma_failed(dev, (res == -EAGAIN) ? -EIO : res);
    }
}

static void _csma_timer_cb(void *arg)
{
    (void)arg;

    if (_csma_active) {
        _csma_attempt(cc26x2_cc13x2_rf_hal);
    }
}

/* Gives up a transmission that is still in its backoff */
static void _csma_cancel(void)
{
    ztimer_remove(ZTIMER_USEC, &_csma_timer);
    _csma_active = false;
    _csma_due = false;
}

/*
 * Stops RX unless a frame is being received, for the operations that must
 * not disturb a reception: IEEE Std 802.15.4-2024, 11.2.8, "if a request to
 * perform CCA is received by the PHY during reception of a PPDU, CCA shall
 * report a busy medium".
 *
 * A frame that is being received leaves RX as it is. A frame that started
 * just before the stop is received first: the RF Core ends the receive
 * command after it, see cc26x2_cc13x2_rf_rx_stop_unless_receiving(). The
 * interrupt of the end of the command is then enabled to start RX again: a
 * frame that is dropped by the RF Core (CRC error, illegal length) has no
 * other one. Both return -EBUSY.
 */
static int _rx_stop_unless_receiving(void)
{
    unsigned key = irq_disable();
    int res = cc26x2_cc13x2_rf_rx_stop_unless_receiving();

    if (res > 0) {
        /* RX goes on: nothing to start again */
        res = -EBUSY;
    }
    else if (res == -EBUSY) {
        /* the flag is not cleared: if the command has just ended the
         * interrupt has to come */
        _rx_stopping = true;
        RFC_DBELL_NONBUF->RFCPEIEN |= CPE_IRQ_LAST_COMMAND_DONE;
    }
    else if (_rx_stopping) {
        /* a previous request has taken effect meanwhile */
        _rx_stopping = false;
        _last_cmd_irq_release();
    }

    irq_restore(key);

    return res;
}

/*
 * CMD_PROP_TX_ADV has ended, with the result of
 * cc26x2_cc13x2_rf_tx_chain_state(). If the frame requests an ACK the
 * receive command chained to it has ended too, and what it received is
 * looked at here:
 *
 * - The ACK of the frame: the transmission succeeded.
 * - Nothing, or another ACK: -ETIMEDOUT, the ACK did not come.
 * - Another frame: the ACK did not come either, the other node was sending
 *   instead of listening. Its frame is taken as any other. If both nodes
 *   dropped what they receive while they wait for an ACK, neither would
 *   ever get a frame through as long as both have something to send.
 */
static void _tx_done(ieee802154_dev_t *dev)
{
    int res = cc26x2_cc13x2_rf_tx_chain_state(_tx_cca, _tx_wait_ack);
    bool sent = (res == 0);
    tx_state_t tx_state = _tx_state;

    _tx_state = TX_STATE_IDLE;

    if (tx_state == TX_STATE_TX_ACK) {
        _ack_done(dev, res);
        return;
    }

    if (_csma_active) {
        if (res == -EBUSY) {
            _csma_busy(dev);
            return;
        }
        _csma_active = false;
    }

    if (sent && _tx_wait_ack && !_tx_ack_received(dev)) {
        res = -ETIMEDOUT;
    }

    /* -EBUSY: the channel was busy and nothing was sent. The radio stays
     * idle, as the HAL asks, and the upper layer decides what comes next. */
    _tx_result = res;
    if (_ack_pending()) {
        /* a frame that came instead of the ACK is acknowledged first, the
         * upper layer would start the next attempt on top of that */
        _tx_report = true;
        return;
    }
    if (sent) {
        _set_ifs_timer();
    }
    if (_state == STATE_TX) {
        /* it was not given up meanwhile, see _tx_abort() */
        dev->cb(dev, IEEE802154_RADIO_CONFIRM_TX_DONE);
    }
}

/* CMD_PROP_CS has ended: PROP_DONE_IDLE (0x3407) for a clear channel,
 * PROP_DONE_BUSY (0x3408) or PROP_DONE_BUSYTIMEOUT (0x340A) for a busy one
 * ([TRM] Table 25-188). An error status is reported as a busy channel. */
static void _cca_done(ieee802154_dev_t *dev)
{
    _cca_result = (cc26x2_cc13x2_rf_cmd_prop_cs.status == RFC_PROP_DONE_IDLE) ? CCA_RESULT_IDLE
                                                                              : CCA_RESULT_BUSY;
    _cca_pending = false;
    cc26x2_cc13x2_rf_cmd_prop_cs.status = RFC_IDLE;

    dev->cb(dev, IEEE802154_RADIO_CONFIRM_CCA);

    _restore_rx();
}

/*
 * Handler of the RF_CPE0 interrupt. It uses three of the CPE interrupts of
 * the proprietary mode ([TRM] 25.10.3 and Table 25-181):
 *
 * - RX_ENTRY_DONE (bit 23): an entry of the RX queue changed its state to
 *   Finished. For a general data entry this happens after a frame is fully
 *   received, unless the frame is automatically flushed ([TRM] 25.10.4.1).
 *   It is enabled once the RF Core has booted, see
 *   cc26x2_cc13x2_rf_confirm_on(), and stays enabled.
 * - RX_BUF_FULL (bit 22): a frame could not be stored for lack of a free RX
 *   entry ([TRM] Table 25-185). The receive command ends by itself after it,
 *   with PROP_ERROR_RXBUF ([TRM] Table 25-186). Measured: the command ends
 *   about 20 us after the flag, and a frame with a CRC error causes neither
 *   of them. It is enabled like RX_ENTRY_DONE.
 * - LAST_COMMAND_DONE (bit 1): a radio operation command, or the last one of
 *   a chain, has ended ([TRM] 25.3.2.5). It is only enabled while a TX or
 *   a CCA is pending, or while RX is stopping.
 *
 * A flag is set in RFCPEIFG even if it is not enabled in RFCPEIEN, so both
 * registers are checked. Flags are cleared by writing 0 to their bit, with a
 * plain write and not a read-modify-write ([TRM] 25.2.3.1).
 *
 * LAST_COMMAND_DONE does not tell which command has ended. An aborted RX
 * command raises it as well as the end of a TX or of a carrier sense, and the
 * flag of an aborted command can come late, see
 * cc26x2_cc13x2_rfc_abort_cmd(). So the flag only counts once the status
 * field of the command the driver is waiting for has a final value.
 */
void cc26x2_cc13x2_rfc_isr(void)
{
    ieee802154_dev_t *dev = cc26x2_cc13x2_rf_hal;

    /* events of _notify(). A forced transition to idle in the callback of one
     * withdraws the ones after it, see _request_set_idle() */
    for (unsigned ev = 0; (_events >> ev) != 0; ev++) {
        if (_events & (1U << ev)) {
            _events &= ~(1U << ev);
            dev->cb(dev, (ieee802154_trx_ev_t)ev);
        }
    }

    /* Check if CPE_IRQ_RX_ENTRY_DONE is enabled and the flag is present */
    if ((RFC_DBELL->RFCPEIFG & CPE_IRQ_RX_ENTRY_DONE) &&
        (RFC_DBELL->RFCPEIEN & CPE_IRQ_RX_ENTRY_DONE)) {
        RFC_DBELL_NONBUF->RFCPEIFG = ~CPE_IRQ_RX_ENTRY_DONE;
        _handle_rx(dev);
    }

    if ((RFC_DBELL->RFCPEIFG & CPE_IRQ_RX_BUF_FULL) &&
        (RFC_DBELL->RFCPEIEN & CPE_IRQ_RX_BUF_FULL)) {
        RFC_DBELL_NONBUF->RFCPEIFG = ~CPE_IRQ_RX_BUF_FULL;
        /* The receive command is about to end, this waits until it has.
         * Nobody else starts RX again if the frames in the entries were not
         * for this node: the upper layer does not hear of them. Those entries
         * are free by now. */
        _rx_abort();
        _restore_rx();
    }

    if ((RFC_DBELL->RFCPEIFG & CPE_IRQ_LAST_COMMAND_DONE) &&
        (RFC_DBELL->RFCPEIEN & CPE_IRQ_LAST_COMMAND_DONE)) {
        /* Clear the flag before reading the status fields: if the awaited
         * command ends after the read, the flag is raised again. */
        RFC_DBELL_NONBUF->RFCPEIFG = ~CPE_IRQ_LAST_COMMAND_DONE;

        if (_tx_running() &&
            (cc26x2_cc13x2_rf_tx_chain_state(_tx_cca, _tx_wait_ack) != -EAGAIN)) {
            RFC_DBELL_NONBUF->RFCPEIEN &= ~CPE_IRQ_LAST_COMMAND_DONE;
            _tx_done(dev);
        }
        else if (_cca_pending &&
                 cc26x2_cc13x2_rfc_cmd_has_ended(cc26x2_cc13x2_rf_cmd_prop_cs.status)) {
            RFC_DBELL_NONBUF->RFCPEIEN &= ~CPE_IRQ_LAST_COMMAND_DONE;
            _cca_done(dev);
        }
        else if (_rx_stopping && cc26x2_cc13x2_rf_rx_has_ended()) {
            /* the frame that kept RX on is over, a good one was taken care of
             * above, see _rx_entry() */
            _rx_stopping = false;
            _last_cmd_irq_release();
            _restore_rx();
        }
        /* otherwise the flag belongs to a command that was aborted before:
         * keep waiting */
    }
}

static int _write(ieee802154_dev_t *dev, const iolist_t *iolist)
{
    (void)dev;

    int res = cc26x2_cc13x2_rf_write(iolist);

    if (res < 0) {
        return res;
    }

    /* The Frame Control field tells whether an ACK has to be awaited after
     * the frame, and the sequence number which one. */
    uint8_t mhr[3] = { 0 };

    _tx_ack_req = (cc26x2_cc13x2_rf_tx_psdu_read(mhr, sizeof(mhr)) == sizeof(mhr)) &&
                  (mhr[0] & IEEE802154_FCF_ACK_REQ);
    _tx_seq = mhr[2];

    return res;
}

/* Reads the oldest of the frames that wait and closes its reception: the
 * entry goes back to the RX queue whatever the result is, except with
 * -ENOBUFS. */
static int _read(ieee802154_dev_t *dev, void *buf, size_t max_size,
                 ieee802154_rx_info_t *info)
{
    (void)dev;
    rfc_data_entry_general_t *entry;
    const uint8_t *psdu;
    int psdu_len;
    int res;

    /* the upper layer was told about a frame, so one should be waiting */
    entry = cc26x2_cc13x2_rf_recv();
    if (entry == NULL) {
        return -ENOENT;
    }

    psdu = _entry_psdu(entry);
    psdu_len = _entry_psdu_len(entry);

    if (psdu_len < 0) {
        res = -ENOENT;
    }
    else if (buf == NULL) {
        res = 0;
    }
    else if (max_size < (size_t)psdu_len) {
        DEBUG("[cc26x2_cc13x2_rf]: buffer is too small\n");
        /* radio.h: nothing is consumed, the reception stays open */
        _rx_too_long = true;
        return -ENOBUFS;
    }
    else {
        DEBUG("[cc26x2_cc13x2_rf]: reading packet of length %d\n", psdu_len);
        if (info != NULL) {
            /* the RF Core appends the RSSI after the PSDU */
            int8_t rssi = (int8_t)psdu[psdu_len];

            DEBUG("RSSI: %i\n", (int)rssi);
            info->rssi = ieee802154_dbm_to_rssi(rssi);
            info->lqi = _rssi_to_lqi(rssi);
        }
        cc26x2_cc13x2_rf_copy_psdu(buf, psdu, psdu_len);
        res = psdu_len;
    }
    cc26x2_cc13x2_rf_rx_release(entry);
    _rx_open = false;
    _rx_too_long = false;

    return res;
}

static int _len(ieee802154_dev_t *dev)
{
    (void)dev;

    /* the upper layer was told about a frame, so one should be waiting */
    rfc_data_entry_general_t *entry = cc26x2_cc13x2_rf_recv();
    if (entry == NULL) {
        return -ENOENT;
    }

    int psdu_len = _entry_psdu_len(entry);
    if (psdu_len < 0) {
        return -ENOENT;
    }

    return psdu_len;
}

/* Reports an event whose result is known inside a request. The upper layer
 * gets it from the interrupt, like the other ones, and not from inside its
 * own request. */
static void _notify(ieee802154_trx_ev_t ev)
{
    unsigned key = irq_disable();

    _events |= 1U << ev;
    NVIC_SetPendingIRQ(RF_CPE0_IRQN);
    irq_restore(key);
}

static int _off(ieee802154_dev_t *dev)
{
    (void)dev;

    /* a frame that comes in from now on must not change the state again */
    NVIC_DisableIRQ(RF_CPE0_IRQN);

    /* nothing of the MAC timing or of a pending operation survives */
    timer_stop(CC26X2_CC13X2_RF_TIMER);
    _cfg.ifs = false;
    _rx_stopping = false;
    _cca_pending = false;
    _rx_open = false;
    _rx_too_long = false;
    _tx_report = false;
    _events = 0;
    _csma_cancel();
    _tx_state = TX_STATE_IDLE;
    _state = STATE_IDLE;

    cc26x2_cc13x2_rf_off();
    /* also a frame that has just come in: it must not show up when the radio
     * is switched on again */
    cc26x2_cc13x2_rf_rx_release_all();

    return 0;
}

/*
 * Whether the channel is busy for a CCA without a measurement: a frame is
 * being received, or has just come in and its interrupt is still to be
 * served, or its ACK is due. IEEE Std 802.15.4-2024, 11.2.8: "if a request
 * to perform CCA is received by the PHY during reception of a PPDU, CCA
 * shall report a busy medium".
 */
static bool _rx_busy_or_ack_due(void)
{
    return _ack_pending() || cc26x2_cc13x2_rf_rx_receiving() ||
           (cc26x2_cc13x2_rf_rx_next() != NULL);
}

/*
 * Drops a CCA that runs as CMD_PROP_CS, for a forced state change, which
 * "aborts any ongoing operation" (radio HAL). No confirmation follows.
 */
static void _cca_abort(void)
{
    if (_cca_pending) {
        cc26x2_cc13x2_rfc_abort_cmd(&cc26x2_cc13x2_rf_cmd_prop_cs.status);
        _cca_pending = false;
        _last_cmd_irq_release();
    }
}

/*
 * CCA mode 1 (IEEE Std 802.15.4-2024, 11.2.8), in the order of
 * at86rf215_cca(): a reception or a due ACK makes the channel busy without a
 * measurement. While the receiver runs, the CCA is its own, see
 * cc26x2_cc13x2_rf_rx_cca(), and RX goes on, but for a short stop after it on
 * a clear channel. Otherwise the RF Core senses the carrier with CMD_PROP_CS.
 * The result is decided with the interrupts off: a frame may come in or end
 * during the measurement, and its ACK be scheduled.
 */
static int _request_cca(void)
{
    unsigned key;
    int res;

    /* one radio operation command at a time ([TRM] 25.3.2.5) */
    if ((_tx_state == TX_STATE_TX) || _csma_active || _cca_pending) {
        return -EBUSY;
    }

    key = irq_disable();
    _cca_result = CCA_RESULT_NONE;
    if (_rx_busy_or_ack_due()) {
        _cca_result = CCA_RESULT_BUSY;
        _notify(IEEE802154_RADIO_CONFIRM_CCA);
        irq_restore(key);
        return 0;
    }
    irq_restore(key);

    res = cc26x2_cc13x2_rf_rx_cca();

    key = irq_disable();
    if ((res > 0) || _rx_busy_or_ack_due() || (_rx_stop_unless_receiving() != 0)) {
        _cca_result = CCA_RESULT_BUSY;
    }
    else if (res == 0) {
        /* clear; the check for a reception has ended RX */
        _cca_result = CCA_RESULT_IDLE;
        _restore_rx();
    }
    if (_cca_result != CCA_RESULT_NONE) {
        _notify(IEEE802154_RADIO_CONFIRM_CCA);
        irq_restore(key);
        return 0;
    }

    /* The receiver is off: the RF Core senses the carrier with a radio
     * operation command of its own. */
    _cca_pending = true;
    _last_cmd_irq_wait();

    res = cc26x2_cc13x2_rf_request_cca();
    if (res != 0) {
        _cca_pending = false;
        _last_cmd_irq_release();
        _restore_rx();
    }
    irq_restore(key);

    return res;
}

/* IEEE802154_HAL_OP_TRANSMIT */
static int _request_transmit(void)
{
    int res;
    unsigned key;

    assert(_is_idle());

    if (_csma_conf.retries > 0) {
        /* CSMA-CA: the frame goes out after a backoff and a CCA. The IFS
         * does not hold the request back, it is waited for when the backoff
         * is over. */
        key = irq_disable();

        _tx_result = -EAGAIN;
        _tx_frame_pending = false;
        _state = STATE_TX;
        _csma_nb = 0;
        _csma_be = _csma_conf.min_be;
        _csma_active = true;
        _csma_backoff();
        irq_restore(key);
        return 0;
    }
    if (_cfg.ifs) {
        DEBUG("[cc26x2_cc13x2_rf]: waiting IFS period\n");
        return -EBUSY;
    }

    _tx_result = -EAGAIN;
    _tx_frame_pending = false;
    /* set before the start: the interrupt of the end reads it */
    _state = STATE_TX;

    res = _tx_submit(_csma_conf.retries == 0);
    if (res > 0) {
        /* a frame has just come in and may need its ACK, see _tx_submit() */
        _tx_result = -EBUSY;
        _notify(IEEE802154_RADIO_CONFIRM_TX_DONE);
        return 0;
    }
    if (res < 0) {
        _state = STATE_IDLE;
    }
    return res;
}

/* IEEE802154_HAL_OP_SET_RX */
static int _request_set_rx(void)
{
    int res;
    unsigned key;

    if (_state != STATE_IDLE && _state != STATE_RX) {
        return -EBUSY;
    }

    /* an interrupt between the steps must not start an ACK unseen */
    key = irq_disable();
    if (_rx_too_long) {
        /* the upper layer goes on without the frame that did not fit:
         * its reception is closed and it is not indicated again */
        _rx_too_long = false;
        _rx_open = false;
        cc26x2_cc13x2_rf_rx_release(cc26x2_cc13x2_rf_recv());
    }
    if (_ack_pending() || _cca_pending) {
        /* RX is started again when the ACK has been sent or the carrier
         * sense of the CCA has ended */
        _state = STATE_RX;
        irq_restore(key);
        return 0;
    }

    /* -ENOBUFS: every RX entry holds a frame, and not all of them have been
     * looked at yet. RX is started when the upper layer has read one and asks
     * again. */
    res = cc26x2_cc13x2_rf_rx_start();
    if ((res != 0) && (res != -ENOBUFS)) {
        _state = STATE_IDLE;
        irq_restore(key);
        return res;
    }
    _state = STATE_RX;
    /* a frame that was kept while the upper layer could not take it */
    if (!_rx_open && (cc26x2_cc13x2_rf_recv() != NULL)) {
        _rx_open = true;
        _notify(IEEE802154_RADIO_INDICATION_RX_DONE);
    }
    irq_restore(key);
    return 0;
}

/*
 * Cuts what is being sent, for a forced transition to idle: the carrier sense,
 * the frame or the wait for its ACK, or the ACK of a received frame. There is
 * no TX_DONE for it, also not if it has ended and only waits for an ACK of
 * ours, see _tx_done().
 */
static void _tx_abort(ieee802154_dev_t *dev)
{
    _tx_report = false;
    if (!_tx_running()) {
        return;
    }

    int res = cc26x2_cc13x2_rf_abort_transmit(_tx_cca, _tx_wait_ack);
    if (res == -EAGAIN) {
        /* the RF Core does not answer: the interrupt tells the end */
        return;
    }
    if (_ack_pending()) {
        _ack_done(dev, res);
        _last_cmd_irq_release();
        return;
    }
    _tx_state = TX_STATE_IDLE;
    _last_cmd_irq_release();

    if (res == 0) {
        /* the frame was out, and its ACK may have come in */
        _set_ifs_timer();
        if (_tx_wait_ack) {
            _tx_ack_received(dev);
        }
    }
}

/*
 * Withdraws the events of _notify() that the interrupt has not delivered yet.
 * A frame that was about to be indicated is indicated by the next SET_RX.
 */
static void _events_withdraw(void)
{
    if (_events & (1U << IEEE802154_RADIO_INDICATION_RX_DONE)) {
        _rx_open = false;
    }
    _events = 0;
}

/*
 * IEEE802154_HAL_OP_SET_IDLE
 *
 * Without `force` what has begun goes on to its end, as for the transceiver
 * task of IEEE Std 802.15.4-2024, 6.6.2, and the answer is -EBUSY. With
 * `force` it is cut, as the radio HAL asks for, also an ACK that is on the air.
 *
 * Once the radio is in idle nothing of ours starts on the air and no event
 * comes. A frame that has come in whole, but that the interrupt has not looked
 * at yet, is dropped if it needs an ACK, and otherwise kept for the next
 * SET_RX, see _rx_entry().
 */
static int _request_set_idle(ieee802154_dev_t *dev, bool force)
{
    int res = 0;
    unsigned key;

    if (!force && _state != STATE_IDLE && _state != STATE_RX) {
        return -EBUSY;
    }
    /* an interrupt between the steps must not restart RX */
    key = irq_disable();

    if (force) {
        /* first, so that no ACK starts, see _rx_entry() */
        _state = STATE_IDLE;
        _csma_cancel();
        _rx_abort();
        _tx_abort(dev);
        _cca_abort();
        _events_withdraw();
        _handle_rx(dev);
    }
    else if (_ack_pending() || _cca_pending || (_events != 0) ||
             (_rx_stop_unless_receiving() != 0)) {
        /* a frame is being received or its ACK is not out yet, the carrier
         * sense of a CCA runs, or an event is still to be delivered */
        res = -EBUSY;
    }
    else if (cc26x2_cc13x2_rf_rx_next() != NULL) {
        /* a frame has just come in and may need its ACK now */
        _restore_rx();
        res = -EBUSY;
    }
    else {
        _state = STATE_IDLE;
    }
    irq_restore(key);
    return res;
}

static int _request_op(ieee802154_dev_t *dev, ieee802154_hal_op_t op, void *ctx)
{
    switch (op) {
    case IEEE802154_HAL_OP_TRANSMIT:
        return _request_transmit();
    case IEEE802154_HAL_OP_SET_RX:
        return _request_set_rx();
    case IEEE802154_HAL_OP_SET_IDLE:
        assert(ctx);
        return _request_set_idle(dev, *((bool *)ctx));
    case IEEE802154_HAL_OP_CCA:
        return _request_cca();
    default:
        assert(false);
        return -ENOTSUP;
    }
}

static int _confirm_op(ieee802154_dev_t *dev, ieee802154_hal_op_t op, void *ctx)
{
    (void)dev;

    ieee802154_tx_info_t *info = ctx;

    switch (op) {
    case IEEE802154_HAL_OP_TRANSMIT:
        if (_tx_result == -EAGAIN) {
            return -EAGAIN;
        }
        int res = _tx_result;
        _tx_result = -EAGAIN;
        /* after a forced idle the radio may already be in RX */
        if (_state == STATE_TX) {
            _state = STATE_IDLE;
        }
        if (res == -EBUSY) {
            /* the CCA before the transmission found the channel busy, or
             * CSMA-CA failed */
            res = 0;
            if (info != NULL) {
                info->status = TX_STATUS_MEDIUM_BUSY;
            }
        }
        else if (res == -ETIMEDOUT) {
            /* the frame was sent and its ACK did not come */
            res = 0;
            if (info != NULL) {
                info->status = TX_STATUS_NO_ACK;
            }
        }
        else if (res == 0 && info != NULL) {
            info->status = _tx_frame_pending ? TX_STATUS_FRAME_PENDING
                                             : TX_STATUS_SUCCESS;
        }
        return res;
    case IEEE802154_HAL_OP_SET_RX:
        /* RX runs again once the ACK is out or the carrier sense has ended */
        return (_state == STATE_RX && !_ack_pending() &&
                !_cca_pending) ? 0 : -EAGAIN;
    case IEEE802154_HAL_OP_SET_IDLE:
        return _is_idle() ? 0 : -EAGAIN;
    case IEEE802154_HAL_OP_CCA:
        if (_cca_result == CCA_RESULT_NONE) {
            return -EAGAIN;
        }
        assert(ctx != NULL);
        *((bool *)ctx) = _cca_result == CCA_RESULT_IDLE;
        _cca_result = CCA_RESULT_NONE;
        return 0;
    default:
        assert(false);
        return -ENOTSUP;
    }
}

static int _request_on(ieee802154_dev_t *dev)
{
    (void)dev;
    cc26x2_cc13x2_rf_request_on();
    return 0;
}

static int _confirm_on(ieee802154_dev_t *dev)
{
    (void)dev;
    return cc26x2_cc13x2_rf_confirm_on();
}

static int _set_cca_threshold(ieee802154_dev_t *dev, int8_t threshold)
{
    (void)dev;
    cc26x2_cc13x2_rf_set_cca_threshold(threshold);
    return 0;
}

static int _set_cca_mode(ieee802154_dev_t *dev, ieee802154_cca_mode_t mode)
{
    (void)dev;

    if (mode == IEEE802154_CCA_MODE_ED_THRESHOLD) {
        return 0;
    }

    return -ENOTSUP;
}

/* Puts a PHY configuration in the commands of the setup. The mode is the last
 * check: it is set if it exists. */
static int _load_phy(const ieee802154_mr_fsk_conf_t *conf)
{
    if ((conf->mod_ord != 2) || (conf->fec != IEEE802154_FEC_NONE) ||
        (cc26x2_cc13x2_rf_set_fsk_mode(conf->srate, conf->mod_idx) != 0)) {
        DEBUG("[cc26x2_cc13x2_rf]: MR-FSK mode not supported\n");
        return -EINVAL;
    }
    cc26x2_cc13x2_rf_set_chan(conf->super.channel);
    cc26x2_cc13x2_rf_set_tx_pwr(conf->super.pow);

    return 0;
}

/*
 * With IEEE802154_PHY_MR_FSK conf is an ieee802154_mr_fsk_conf_t: its symbol
 * rate and modulation index select the mode. With any other phy_mode only the
 * channel and the TX power are applied.
 *
 * Everything is checked first and applied with one setup. If a value is not
 * valid or the setup fails, the configuration stays as it was.
 */
static int _config_phy(ieee802154_dev_t *dev, const ieee802154_phy_conf_t *conf)
{
    (void)dev;
    ieee802154_mr_fsk_conf_t phy_conf = _phy_conf;
    int res;

    if (!cc26x2_cc13x2_rf_chan_is_valid(conf->channel)) {
        DEBUG("[cc26x2_cc13x2_rf]: no channel %u in the band\n", conf->channel);
        return -EINVAL;
    }
    if (conf->phy_mode == IEEE802154_PHY_MR_FSK) {
        phy_conf = *(const ieee802154_mr_fsk_conf_t *)conf;
    }
    else {
        phy_conf.super.channel = conf->channel;
        phy_conf.super.pow = conf->pow;
    }

    if ((res = _load_phy(&phy_conf)) != 0) {
        return res;
    }

    DEBUG("[cc26x2_cc13x2_rf]: channel %d, TX pwr: %d dBm\n", conf->channel, conf->pow);

    if ((res = cc26x2_cc13x2_rf_run_setup()) != 0) {
        /* a later setup must not bring what has failed now */
        _load_phy(&_phy_conf);
        return res;
    }
    _phy_conf = phy_conf;

    return 0;
}

static int _config_addr_filter(ieee802154_dev_t *dev, ieee802154_af_cmd_t cmd, const void *value)
{
    (void)dev;
    const uint16_t *pan_id = value;

    switch (cmd) {
    case IEEE802154_AF_SHORT_ADDR:
        memcpy(&_short_addr, value, sizeof(_short_addr));
        break;
    case IEEE802154_AF_EXT_ADDR:
        memcpy(&_long_addr, value, sizeof(_long_addr));
        break;
    case IEEE802154_AF_PANID:
        _pan_id = *pan_id;
        break;
    case IEEE802154_AF_PAN_COORD:
        return -ENOTSUP;
    }

    return 0;
}

static int _set_csma_params(ieee802154_dev_t *dev,
                            const ieee802154_csma_be_t *bd,
                            int8_t retries)
{
    (void)dev;

    if (bd != NULL) {
        _csma_conf.min_be = bd->min;
        _csma_conf.max_be = bd->max;
    }
    _csma_conf.retries = retries;

    return 0;
}

static int _config_src_addr_match(ieee802154_dev_t *dev, ieee802154_src_match_t cmd,
                                  const void *value)
{
    (void)dev;

    switch (cmd) {
    case IEEE802154_SRC_MATCH_EN:
        _ack[0] = IEEE802154_FCF_TYPE_ACK;
        if (*((const bool *)value)) {
            _ack[0] |= IEEE802154_FCF_FRAME_PEND;
        }
        break;
    default:
        return -ENOTSUP;
    }
    return 0;
}

static int _set_frame_filter_mode(ieee802154_dev_t *dev, ieee802154_filter_mode_t mode)
{
    (void)dev;

    switch (mode) {
    case IEEE802154_FILTER_ACCEPT:
        _cfg.promisc = false;
        _cfg.auto_ack = !IS_ACTIVE(CONFIG_IEEE802154_AUTO_ACK_DISABLE);
        break;
    case IEEE802154_FILTER_PROMISC:
        _cfg.promisc = true;
        _cfg.auto_ack = false;
        break;
    default:
        return -ENOTSUP;
    }

    return 0;
}

static int _get_frame_filter_mode(ieee802154_dev_t *dev,
                                  ieee802154_filter_mode_t *mode)
{
    (void)dev;

    if (_cfg.promisc) {
        *mode = IEEE802154_FILTER_PROMISC;
    }
    else {
        *mode = IEEE802154_FILTER_ACCEPT;
    }

    return 0;
}

void cc26x2_cc13x2_rf_hal_setup(ieee802154_dev_t *hal)
{
    /* There is one radio and its state is global, so hal->priv is not
     * used. The descriptor is kept for the interrupt handler. */
    hal->driver = &cc26x2_cc13x2_rf_ops;
    cc26x2_cc13x2_rf_hal = hal;

    _init();
}

static const ieee802154_radio_ops_t cc26x2_cc13x2_rf_ops = {
    .caps = IEEE802154_CAP_SUB_GHZ
          | IEEE802154_CAP_AUTO_ACK
          | IEEE802154_CAP_AUTO_CSMA
          | IEEE802154_CAP_IRQ_ACK_TIMEOUT
          | IEEE802154_CAP_IRQ_TX_DONE
          | IEEE802154_CAP_IRQ_CCA_DONE
          | IEEE802154_CAP_PHY_MR_FSK
          | IEEE802154_CAP_REG_RETENTION,

    .write = _write,
    .read = _read,
    .len = _len,
    .off = _off,
    .request_on = _request_on,
    .confirm_on = _confirm_on,
    .request_op = _request_op,
    .confirm_op = _confirm_op,
    .set_cca_threshold = _set_cca_threshold,
    .set_cca_mode = _set_cca_mode,
    .config_phy = _config_phy,
    .config_addr_filter = _config_addr_filter,
    .config_src_addr_match = _config_src_addr_match,
    .set_csma_params = _set_csma_params,
    .set_frame_filter_mode = _set_frame_filter_mode,
    .get_frame_filter_mode = _get_frame_filter_mode,
};

static void _timer_cb(void *arg, int chan)
{
    (void)arg;

    if (chan == MAC_TIMER_CHAN_IFS) {
        _cfg.ifs = false;
        if (_csma_due) {
            /* a backoff of CSMA-CA ended during the IFS */
            _csma_attempt(cc26x2_cc13x2_rf_hal);
        }
        else {
            _restore_rx();
        }
    }

    /* the timer only runs for the IFS */
    if (!_cfg.ifs) {
        timer_stop(CC26X2_CC13X2_RF_TIMER);
    }
}

/* Prepare the driver: command structures, RX queue, timer and, on boards with
 * an RF switch, its pins. The RF Core stays off. */
static void _init(void)
{
    _ack[0] = IEEE802154_FCF_TYPE_ACK; /* FCF */
    _ack[1] = 0; /* FCF */

    cc26x2_cc13x2_rf_internal_init();

    int result = timer_init(CC26X2_CC13X2_RF_TIMER, CC26X2_CC13X2_RF_TIMER_FREQ,
                            _timer_cb, NULL);
    assert(result >= 0);
    (void)result;
    timer_stop(CC26X2_CC13X2_RF_TIMER);
}
