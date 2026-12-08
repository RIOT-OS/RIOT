/*
 * SPDX-FileCopyrightText: 2017 Freie Universität Berlin
 * SPDX-License-Identifier: LGPL-2.1-only
 */

/**
 * @{
 *
 * @file
 * @author  Martine Lenders <m.lenders@fu-berlin.de>
 */

#include <assert.h>
#include <inttypes.h>
#include <kernel_defines.h>

#include "net/gnrc/netif/internal.h"
#include "net/gnrc/ipv6/nib.h"
#include "net/gnrc/ndp.h"

#include "_nib-6ln.h"
#include "_nib-6lr.h"
#include "_nib-slaac.h"

#define ENABLE_DEBUG 0
#include "debug.h"

#if IS_ACTIVE(CONFIG_GNRC_IPV6_NIB_6LN) && !IS_ACTIVE(CONFIG_GNRC_IPV6_NIB_6LR) && \
    !IS_ACTIVE(CONFIG_GNRC_IPV6_NIB_6LBR) && !IS_ACTIVE(CONFIG_GNRC_IPV6_NIB_ARSM)
#  pragma message \
    "\nWarning: You are using pure RFC6775-compatible Neighbor Discovery.\n" \
    "Some other network stacks (Linux, lwip) do not implement RFC6775 and\n" \
    "might encounter problems reaching this node.\n" \
    "You can enable compatibility with such stacks with CONFIG_GNRC_IPV6_NIB_ARSM."
#endif

#if IS_ACTIVE(CONFIG_GNRC_IPV6_NIB_6LN)

static char addr_str[IPV6_ADDR_MAX_STR_LEN];

extern void _handle_search_rtr(gnrc_netif_t *netif);

static bool _is_iface_eui64(gnrc_netif_t *netif, const eui64_t *eui64)
{
    eui64_t iface_eui64;
    int res = gnrc_netif_get_eui64(netif, &iface_eui64);
    return (res == sizeof(eui64_t)) &&
           (iface_eui64.uint64.u64 == eui64->uint64.u64);
}

bool _resolve_addr_from_ipv6(const ipv6_addr_t *dst, gnrc_netif_t *netif,
                             gnrc_ipv6_nib_nc_t *nce)
{
    bool res = (netif != NULL) && gnrc_netif_is_6ln(netif) &&
               ipv6_addr_is_link_local(dst);

    if (res) {
        uint8_t l2addr_len;

        if ((l2addr_len = gnrc_netif_ipv6_iid_to_addr(netif,
                                                      (eui64_t *)&dst->u64[1],
                                                      nce->l2addr)) > 0) {
            DEBUG("nib: resolve address %s%%%u by reverse translating to ",
                  ipv6_addr_to_str(addr_str, dst, sizeof(addr_str)),
                  (unsigned)netif->pid);
            nce->l2addr_len = l2addr_len;
            DEBUG("%s\n",
                  gnrc_netif_addr_to_str(nce->l2addr, nce->l2addr_len,
                                         addr_str));
            memcpy(&nce->ipv6, dst, sizeof(nce->ipv6));
            nce->info = 0;
            nce->info |= (netif->pid << GNRC_IPV6_NIB_NC_INFO_IFACE_POS) &
                         GNRC_IPV6_NIB_NC_INFO_IFACE_MASK;
            nce->info |= GNRC_IPV6_NIB_NC_INFO_NUD_STATE_REACHABLE;
            nce->info |= GNRC_IPV6_NIB_NC_INFO_AR_STATE_REGISTERED;
        }
        else {
            res = false;
        }
    }
    return res;
}

int _build_ll_ipv6_from_addr(gnrc_netif_t *netif, const uint8_t *l2addr, uint8_t l2addr_len,
                             ipv6_addr_t *ipv6addr)
{
    /* Reverse of _resolve_addr_from_ipv6. */

    if (netif == NULL) {
        return -ENOENT;
    }

    /* Only supported for 6LN nodes. */
    if (!gnrc_netif_is_6ln(netif)) {
        return -ENOTSUP;
    }

    /* Set IPv6 link-local prefix. */
    *ipv6addr = ipv6_addr_link_local_prefix;

    /* Build interface identifier based on l2 address. */
    int res = gnrc_netif_ipv6_iid_from_addr(netif, l2addr, l2addr_len,
                                            (eui64_t *)&ipv6addr->u64[1]);
    if (res < 0) {
        return res;
    }

    return sizeof(ipv6_addr_t);
}

uint8_t _handle_aro(gnrc_netif_t *netif, const ipv6_hdr_t *ipv6,
                    const icmpv6_hdr_t *icmpv6,
                    const sixlowpan_nd_opt_ar_t *aro, const ndp_opt_t *sl2ao,
                    _nib_onl_entry_t *nce)
{
    assert(netif != NULL);
    if (gnrc_netif_is_6ln(netif) && (aro->len == SIXLOWPAN_ND_OPT_AR_LEN)) {
        DEBUG("nib: valid ARO received\n");
        DEBUG(" - length: %u\n", aro->len);
        DEBUG(" - status: %u\n", aro->status);
        DEBUG(" - registration lifetime: %u\n", byteorder_ntohs(aro->ltime));
        DEBUG(" - EUI-64: %02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x\n",
              aro->eui64.uint8[0], aro->eui64.uint8[1], aro->eui64.uint8[2],
              aro->eui64.uint8[3], aro->eui64.uint8[4], aro->eui64.uint8[5],
              aro->eui64.uint8[6], aro->eui64.uint8[7]);
        if (icmpv6->type == ICMPV6_NBR_ADV) {
            assert(nce);
            if (!_is_iface_eui64(netif, &aro->eui64)) {
                DEBUG("nib: ARO EUI-64 is not mine, ignoring ARO\n");
                return _ADDR_REG_STATUS_IGNORE;
            }
            switch (aro->status) {
                case SIXLOWPAN_ND_STATUS_SUCCESS: {
                    uint16_t ltime = byteorder_ntohs(aro->ltime);
                    uint32_t rereg_time;
                    int idx = gnrc_netif_ipv6_addr_idx(netif, &ipv6->dst);

                    if (idx < 0) {
                        DEBUG("nib: Address %s is not assigned to interface "
                              "%d ignoring ARO\n",
                              ipv6_addr_to_str(addr_str, &ipv6->dst,
                                               sizeof(addr_str)), netif->pid);
                        return _ADDR_REG_STATUS_IGNORE;
                    }
                    if (ltime > 0) {
                        /* if ltime 1min, reschedule NS in 30sec, otherwise 1min
                         * before timeout */
                        rereg_time = (ltime == 1U) ? (30 * MS_PER_SEC) :
                                     (ltime - 1U) * SEC_PER_MIN * MS_PER_SEC;
                    }
                    else {
                        DEBUG("nib: ARO lifetime in NA is not supposed to be 0. "
                              "Ignoring ARO.\n");
                         return _ADDR_REG_STATUS_IGNORE;
                    }
                    DEBUG("nib: Address registration of %s successful. "
                          "Scheduling re-registration in %" PRIu32 "ms\n",
                          ipv6_addr_to_str(addr_str, &ipv6->dst,
                                           sizeof(addr_str)), rereg_time);
                     _handle_valid_addr(&netif->ipv6.addrs[idx]);
                    _evtimer_add(&netif->ipv6.addrs[idx],
                                 GNRC_IPV6_NIB_REREG_ADDRESS,
                                 &netif->ipv6.addrs_timers[idx],
                                 rereg_time);
                    break;
                }
                /* Address registration errors are not sent back to the source address
                   of the NS due to a possible risk of L2 address collision. Instead,
                   the NA is sent to the link-local IPv6 address with the Interface ID
                   part derived from the EUI-64 field of the ARO as per [RFC4944].
                   [RFC 6775](https://datatracker.ietf.org/doc/html/rfc6775#section-6.5.2) */
                case SIXLOWPAN_ND_STATUS_DUP: {
                    DEBUG("nib: Address registration reports duplicate. "
                          "Removing address %s%%%u\n",
                          ipv6_addr_to_str(addr_str,
                                           &ipv6->dst,
                                           sizeof(addr_str)), netif->pid);
                    gnrc_netif_ipv6_addr_remove_internal(netif, &ipv6->dst);
                    /* TODO: generate new address */
                    break;
                }
                case SIXLOWPAN_ND_STATUS_NC_FULL: {
                    DEBUG("nib: Router's neighbor cache is full\n");
                    _nib_dr_entry_t *dr = _nib_drl_get(&ipv6->src, netif->pid);
                    assert(dr != NULL); /* otherwise we wouldn't be here */
                    _nib_drl_remove(dr);
                    if (_nib_drl_iter(NULL) == NULL) { /* no DRL left */
                        DEBUG("nib: Searching new router for DAD\n");
                        netif->ipv6.rs_sent = 0;
                        /* search (hopefully) new router */
                        _handle_search_rtr(netif);
                    }
                    else {
                        DEBUG("nib: Using a different router for DAD\n");
                        assert(dr->next_hop != NULL);
                        _handle_rereg_addresses_netif(netif);
                    }
                    break;
                }
            }
            return aro->status;
        }
#if IS_ACTIVE(CONFIG_GNRC_IPV6_NIB_6LR)
        else if (gnrc_netif_is_6lr(netif) &&
                 (icmpv6->type == ICMPV6_NBR_SOL)) {
            return _reg_addr_upstream(netif, ipv6, icmpv6, aro, sl2ao, nce);
        }
#else   /* CONFIG_GNRC_IPV6_NIB_6LR */
        (void)sl2ao;
        (void)nce;
#endif  /* CONFIG_GNRC_IPV6_NIB_6LR */
    }
    else if (aro->len != SIXLOWPAN_ND_OPT_AR_LEN) {
        DEBUG("nib: ARO of unexpected length %u, ignoring ARO\n", aro->len);
    }
    return _ADDR_REG_STATUS_IGNORE;
}

void _handle_rereg_address(const ipv6_addr_t *addr)
{
    gnrc_netif_t *netif = gnrc_netif_get_by_ipv6_addr(addr);

    if (netif == NULL) {
        DEBUG("nib: Couldn't re-register %s, address wasn't assigned to any "
              "interface anymore.\n",
              ipv6_addr_to_str(addr_str, addr, sizeof(addr_str)));
        return;
    }

    gnrc_netif_acquire(netif);
    _nib_dr_entry_t *router = _nib_drl_get(NULL, netif->pid);
    int idx;
    if (ipv6_addr_is_unspecified(addr) ||
        (idx = gnrc_netif_ipv6_addr_idx(netif, addr)) < 0) {
        DEBUG("nib: Couldn't re-register. Address was probably removed\n");
    }
    else if (!router || !_is_reachable(router->next_hop)) {
        DEBUG("nib: Couldn't re-register. Router was probably removed\n");
        /* The router should actually not be unreachable,
           because this case should be handled by NUD. */
        netif->ipv6.rs_sent = 0;
        _handle_search_rtr(netif);
    }
    else if (_get_nud_state(router->next_hop) == GNRC_IPV6_NIB_NC_INFO_NUD_STATE_DELAY ||
             _get_nud_state(router->next_hop) == GNRC_IPV6_NIB_NC_INFO_NUD_STATE_PROBE) {
        /* the timer polls every netif->ipv6.retrans_time ms if NUD
            can be done using that address */
        DEBUG("nib: Rescheduling with %s\n",
              ipv6_addr_to_str(addr_str, addr, sizeof(addr_str)));
        _evtimer_add(&netif->ipv6.addrs[idx],
                     GNRC_IPV6_NIB_REREG_ADDRESS,
                     &netif->ipv6.addrs_timers[idx],
                     netif->ipv6.retrans_time);
    }
    else {
        DEBUG("nib: Re-registering %s",
              ipv6_addr_to_str(addr_str, addr, sizeof(addr_str)));
        DEBUG(" with upstream router %s\n",
              ipv6_addr_to_str(addr_str, &router->next_hop->ipv6, sizeof(addr_str)));
        _evtimer_del(&router->next_hop->nud_timeout);
        _set_nud_state(netif, router->next_hop, GNRC_IPV6_NIB_NC_INFO_NUD_STATE_PROBE);
        _probe_nbr(router->next_hop, true, addr);
    }
    gnrc_netif_release(netif);
}

void _handle_rereg_addresses_netif(gnrc_netif_t *netif)
{
    gnrc_netif_acquire(netif);
    for (int i = 0; i < CONFIG_GNRC_NETIF_IPV6_ADDRS_NUMOF; i++) {
        uint8_t flags = netif->ipv6.addrs_flags[i] & GNRC_NETIF_IPV6_ADDRS_FLAGS_STATE_MASK;
        if (flags != 0 &&
            flags != GNRC_NETIF_IPV6_ADDRS_FLAGS_STATE_DEPRECATED &&
            flags != GNRC_NETIF_IPV6_ADDRS_FLAGS_STATE_VALID) {
            if (!ipv6_addr_is_link_local(&netif->ipv6.addrs[i])) {
                _handle_rereg_address(&netif->ipv6.addrs[i]);
            }
        }
    }
    gnrc_netif_release(netif);
}

#if IS_ACTIVE(CONFIG_GNRC_IPV6_NIB_MULTIHOP_P6C)
_nib_abr_entry_t *_handle_abro(const sixlowpan_nd_opt_abr_t *abro)
{
    _nib_abr_entry_t *abr = NULL;

    if (abro->len != SIXLOWPAN_ND_OPT_ABR_LEN) {
        /* ignore silently */
        return NULL;
    }
    abr = _nib_abr_add(&abro->braddr);
    if (abr != NULL) {
        uint32_t abro_version = sixlowpan_nd_opt_abr_get_version(abro);
        /* correct for default value */
        uint32_t ltime_ms = MS_PER_SEC * SEC_PER_MIN *
                            gnrc_sixlowpan_nd_opt_get_ltime(abro);

        if (abr->version >= abro_version) {
            abr->version = abro_version;
            abr->valid_until_ms = evtimer_now_msec() + ltime_ms;
        }
        _evtimer_add(abr, GNRC_IPV6_NIB_ABR_TIMEOUT, &abr->timeout,
                     ltime_ms);
    }
    return abr;
}
#endif /* CONFIG_GNRC_IPV6_NIB_MULTIHOP_P6C */

#if IS_ACTIVE(CONFIG_GNRC_IPV6_NIB_MULTIHOP_P6C)
uint32_t _handle_6co(const icmpv6_hdr_t *icmpv6,
                     const sixlowpan_nd_opt_6ctx_t *sixco,
                     _nib_abr_entry_t *abr)
#else   /* CONFIG_GNRC_IPV6_NIB_MULTIHOP_P6C */
uint32_t _handle_6co(const icmpv6_hdr_t *icmpv6,
                     const sixlowpan_nd_opt_6ctx_t *sixco)
#endif  /* CONFIG_GNRC_IPV6_NIB_MULTIHOP_P6C */
{
    uint16_t ltime;

#ifdef MODULE_GNRC_SIXLOWPAN_CTX
    uint8_t cid;
#endif  /* MODULE_GNRC_SIXLOWPAN_CTX */
    (void)icmpv6;
    if (sixco->len != (sixco->ctx_len > 64U
        ? SIXLOWPAN_ND_OPT_6CTX_LEN_MAX : SIXLOWPAN_ND_OPT_6CTX_LEN_MIN)) {
        DEBUG("nib: received 6CO of invalid length (%u), must be %u\n",
              sixco->len,
              (sixco->ctx_len > 64U) ? SIXLOWPAN_ND_OPT_6CTX_LEN_MAX :
                                       SIXLOWPAN_ND_OPT_6CTX_LEN_MIN);
        return UINT32_MAX;
    }
    ltime = byteorder_ntohs(sixco->ltime);
#ifdef MODULE_GNRC_SIXLOWPAN_CTX
    cid = sixlowpan_nd_opt_6ctx_get_cid(sixco);
    gnrc_sixlowpan_ctx_update(cid, (ipv6_addr_t *)(sixco + 1), sixco->ctx_len,
                              ltime, sixlowpan_nd_opt_6ctx_is_comp(sixco));
#if IS_ACTIVE(CONFIG_GNRC_IPV6_NIB_MULTIHOP_P6C)
    assert(abr != NULL);    /* should have been set in _handle_abro() */
    if (ltime == 0) {
        bf_unset(abr->ctxs, cid);
    }
    else {
        bf_set(abr->ctxs, cid);
    }
#endif  /* CONFIG_GNRC_IPV6_NIB_MULTIHOP_P6C */
#else   /* MODULE_GNRC_SIXLOWPAN_CTX */
#if IS_ACTIVE(CONFIG_GNRC_IPV6_NIB_MULTIHOP_P6C)
    (void)abr;
#endif  /* CONFIG_GNRC_IPV6_NIB_MULTIHOP_P6C */
#endif  /* MODULE_GNRC_SIXLOWPAN_CTX */
    return ltime * SEC_PER_MIN * MS_PER_SEC;
}
#else  /* CONFIG_GNRC_IPV6_NIB_6LN */
typedef int dont_be_pedantic;
#endif /* CONFIG_GNRC_IPV6_NIB_6LN */

/** @} */
