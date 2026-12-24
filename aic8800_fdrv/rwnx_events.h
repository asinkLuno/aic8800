/**
 ******************************************************************************
 *
 * @file rwnx_events.h
 *
 * @brief Trace events definition
 *
 * Copyright (C) RivieraWaves 2012-2019
 *
 ******************************************************************************
 */
#undef TRACE_SYSTEM
#define TRACE_SYSTEM rwnx

#if !defined(_RWNX_EVENTS_H) || defined(TRACE_HEADER_MULTI_READ)
#define _RWNX_EVENTS_H

#include <linux/tracepoint.h>
#include "rwnx_defs.h"
#include "rwnx_tx.h"
#include "rwnx_compat.h"

/*****************************************************************************
 * TRACE function for MGMT TX (FULLMAC)
 ****************************************************************************/
#include "linux/ieee80211.h"

#undef __print_mgmt_info
#define __print_mgmt_info(frame_control, cat, type, p2p) ftrace_print_mgmt_info(p, frame_control, cat, type, p2p)

TRACE_EVENT(
    roc,
    TP_PROTO(u8 vif_idx, u16 freq, unsigned int duration),
    TP_ARGS(vif_idx, freq, duration),
    TP_STRUCT__entry(
        __field(u8, vif_idx)
        __field(u16, freq)
        __field(unsigned int, duration)
                     ),
    TP_fast_assign(
        __entry->vif_idx = vif_idx;
        __entry->freq = freq;
        __entry->duration = duration;
                   ),
    TP_printk("f=%d vif=%d dur=%d",
            __entry->freq, __entry->vif_idx, __entry->duration)
);

TRACE_EVENT(
    cancel_roc,
    TP_PROTO(u8 vif_idx),
    TP_ARGS(vif_idx),
    TP_STRUCT__entry(
        __field(u8, vif_idx)
                     ),
    TP_fast_assign(
        __entry->vif_idx = vif_idx;
                   ),
    TP_printk("vif=%d", __entry->vif_idx)
);

TRACE_EVENT(
    roc_exp,
    TP_PROTO(u8 vif_idx),
    TP_ARGS(vif_idx),
    TP_STRUCT__entry(
        __field(u8, vif_idx)
                     ),
    TP_fast_assign(
        __entry->vif_idx = vif_idx;
                   ),
    TP_printk("vif=%d", __entry->vif_idx)
);

TRACE_EVENT(
    switch_roc,
    TP_PROTO(u8 vif_idx),
    TP_ARGS(vif_idx),
    TP_STRUCT__entry(
        __field(u8, vif_idx)
                     ),
    TP_fast_assign(
        __entry->vif_idx = vif_idx;
                   ),
    TP_printk("vif=%d", __entry->vif_idx)
);

DECLARE_EVENT_CLASS(
    mgmt_template,
    TP_PROTO(u16 freq, u8 vif_idx, u8 sta_idx, struct ieee80211_mgmt *mgmt),
    TP_ARGS(freq, vif_idx, sta_idx, mgmt),
    TP_STRUCT__entry(
        __field(u16, freq)
        __field(u8, vif_idx)
        __field(u8, sta_idx)
        __field(u16, frame_control)
        __field(u8, action_cat)
        __field(u8, action_type)
        __field(u8, action_p2p)
                     ),
    TP_fast_assign(
        __entry->freq = freq;
        __entry->vif_idx = vif_idx;
        __entry->sta_idx = sta_idx;
        __entry->frame_control = mgmt->frame_control;
        __entry->action_cat = mgmt->u.action.category;
        __entry->action_type = mgmt->u.action.wme_action.action_code;
        __entry->action_p2p = *((u8 *)&mgmt->u.action.category
                                 + MGMT_ACTION_OUI_SUBTYPE_OFFSET);
                   ),
    TP_printk("f=%d vif=%d sta=%d -> %s",
            __entry->freq, __entry->vif_idx, __entry->sta_idx,
              __print_mgmt_info(__entry->frame_control, __entry->action_cat,
                                __entry->action_type, __entry->action_p2p))
);

DEFINE_EVENT(mgmt_template, mgmt_tx,
             TP_PROTO(u16 freq, u8 vif_idx, u8 sta_idx, struct ieee80211_mgmt *mgmt),
             TP_ARGS(freq, vif_idx, sta_idx, mgmt));

DEFINE_EVENT(mgmt_template, mgmt_rx,
             TP_PROTO(u16 freq, u8 vif_idx, u8 sta_idx, struct ieee80211_mgmt *mgmt),
             TP_ARGS(freq, vif_idx, sta_idx, mgmt));

TRACE_EVENT(
    mgmt_cfm,
    TP_PROTO(u8 vif_idx, u8 sta_idx, bool acked),
    TP_ARGS(vif_idx, sta_idx, acked),
    TP_STRUCT__entry(
        __field(u8, vif_idx)
        __field(u8, sta_idx)
        __field(bool, acked)
                     ),
    TP_fast_assign(
        __entry->vif_idx = vif_idx;
        __entry->sta_idx = sta_idx;
        __entry->acked = acked;
                   ),
    TP_printk("vif=%d sta=%d ack=%d",
            __entry->vif_idx, __entry->sta_idx, __entry->acked)
);

/*****************************************************************************
 * TRACE function for TXQ
 ****************************************************************************/

#undef __print_txq
#define __print_txq(txq_idx) ftrace_print_txq(p, txq_idx)

#undef __print_sta
#define __print_sta(sta_idx) ftrace_print_sta(p, sta_idx)

#undef __print_hwq
#define __print_hwq(hwq) ftrace_print_hwq(p, hwq)

#undef __print_hwq_cred
#define __print_hwq_cred(cred) ftrace_print_hwq_cred(p, cred)

#undef __print_mu_info
#define __print_mu_info(mu_info) ftrace_print_mu_info(p, mu_info)

#undef __print_mu_group
#define __print_mu_group(nb, users) ftrace_print_mu_group(p, nb, users)

#undef __print_amsdu
#define __print_amsdu(nb_pkt) ftrace_print_amsdu(p, nb_pkt)


TRACE_EVENT(
    txq_select,
    TP_PROTO(int txq_idx, u16 pkt_ready_up, struct sk_buff *skb),
    TP_ARGS(txq_idx, pkt_ready_up, skb),
    TP_STRUCT__entry(
        __field(u16, txq_idx)
        __field(u16, pkt_ready)
        __field(struct sk_buff *, skb)
                     ),
    TP_fast_assign(
        __entry->txq_idx = txq_idx;
        __entry->pkt_ready = pkt_ready_up;
        __entry->skb = skb;
                   ),
    TP_printk("%s pkt_ready_up=%d skb=%p", __print_txq(__entry->txq_idx),
              __entry->pkt_ready, __entry->skb)
);


DECLARE_EVENT_CLASS(
    hwq_template,
    TP_PROTO(u8 hwq_idx),
    TP_ARGS(hwq_idx),
    TP_STRUCT__entry(
        __field(u8, hwq_idx)
                     ),
    TP_fast_assign(
        __entry->hwq_idx = hwq_idx;
                   ),
    TP_printk("%s", __print_hwq(__entry->hwq_idx))
);

DEFINE_EVENT(hwq_template, hwq_flowctrl_stop,
             TP_PROTO(u8 hwq_idx),
             TP_ARGS(hwq_idx));

DEFINE_EVENT(hwq_template, hwq_flowctrl_start,
             TP_PROTO(u8 hwq_idx),
             TP_ARGS(hwq_idx));


DECLARE_EVENT_CLASS(
    txq_template,
    TP_PROTO(struct rwnx_txq *txq),
    TP_ARGS(txq),
    TP_STRUCT__entry(
        __field(u16, txq_idx)
                     ),
    TP_fast_assign(
        __entry->txq_idx = txq->idx;
                   ),
    TP_printk("%s", __print_txq(__entry->txq_idx))
);

DEFINE_EVENT(txq_template, txq_add_to_hw,
             TP_PROTO(struct rwnx_txq *txq),
             TP_ARGS(txq));

DEFINE_EVENT(txq_template, txq_del_from_hw,
             TP_PROTO(struct rwnx_txq *txq),
             TP_ARGS(txq));


DEFINE_EVENT(txq_template, txq_flowctrl_stop,
             TP_PROTO(struct rwnx_txq *txq),
             TP_ARGS(txq));

DEFINE_EVENT(txq_template, txq_flowctrl_restart,
             TP_PROTO(struct rwnx_txq *txq),
             TP_ARGS(txq));


TRACE_EVENT(
    process_txq,
    TP_PROTO(struct rwnx_txq *txq),
    TP_ARGS(txq),
    TP_STRUCT__entry(
        __field(u16, txq_idx)
        __field(u16, len)
        __field(u16, len_retry)
        __field(s8, credit)
        __field(u16, limit)
                     ),
    TP_fast_assign(
        __entry->txq_idx = txq->idx;
        __entry->len = skb_queue_len(&txq->sk_list);
        __entry->len_retry = txq->nb_retry;
        __entry->credit = txq->credits;
        __entry->limit = txq->push_limit;
                   ),

    TP_printk("%s txq_credits=%d, len=%d, retry_len=%d, push_limit=%d",
              __print_txq(__entry->txq_idx), __entry->credit,
              __entry->len, __entry->len_retry, __entry->limit)
);

DECLARE_EVENT_CLASS(
    txq_reason_template,
    TP_PROTO(struct rwnx_txq *txq, u16 reason),
    TP_ARGS(txq, reason),
    TP_STRUCT__entry(
        __field(u16, txq_idx)
        __field(u16, reason)
        __field(u16, status)
                     ),
    TP_fast_assign(
        __entry->txq_idx = txq->idx;
        __entry->reason = reason;
        __entry->status = txq->status;
                   ),
    TP_printk("%s reason=%s status=%s",
              __print_txq(__entry->txq_idx),
              __print_symbolic(__entry->reason,
                               {RWNX_TXQ_STOP_FULL, "FULL"},
                               {RWNX_TXQ_STOP_CSA, "CSA"},
                               {RWNX_TXQ_STOP_STA_PS, "PS"},
                               {RWNX_TXQ_STOP_VIF_PS, "VPS"},
                               {RWNX_TXQ_STOP_CHAN, "CHAN"},
                               {RWNX_TXQ_STOP_MU_POS, "MU"}),
              __print_flags(__entry->status, "|",
                            {RWNX_TXQ_IN_HWQ_LIST, "IN LIST"},
                            {RWNX_TXQ_STOP_FULL, "FULL"},
                            {RWNX_TXQ_STOP_CSA, "CSA"},
                            {RWNX_TXQ_STOP_STA_PS, "PS"},
                            {RWNX_TXQ_STOP_VIF_PS, "VPS"},
                            {RWNX_TXQ_STOP_CHAN, "CHAN"},
                            {RWNX_TXQ_STOP_MU_POS, "MU"},
                            {RWNX_TXQ_NDEV_FLOW_CTRL, "FLW_CTRL"}))
);

DEFINE_EVENT(txq_reason_template, txq_start,
             TP_PROTO(struct rwnx_txq *txq, u16 reason),
             TP_ARGS(txq, reason));

DEFINE_EVENT(txq_reason_template, txq_stop,
             TP_PROTO(struct rwnx_txq *txq, u16 reason),
             TP_ARGS(txq, reason));


TRACE_EVENT(
    push_desc,
    TP_PROTO(struct sk_buff *skb, struct rwnx_sw_txhdr *sw_txhdr, int push_flags),

    TP_ARGS(skb, sw_txhdr, push_flags),

    TP_STRUCT__entry(
        __field(struct sk_buff *, skb)
        __field(unsigned int, len)
        __field(u16, tx_queue)
        __field(u8, hw_queue)
        __field(u8, push_flag)
        __field(u32, flag)
        __field(s8, txq_cred)
        __field(u8, hwq_cred)
        __field(u16, pkt_cnt)
        __field(u8, mu_info)
                     ),
    TP_fast_assign(
        __entry->skb = skb;
        __entry->tx_queue = sw_txhdr->txq->idx;
        __entry->push_flag = push_flags;
        __entry->hw_queue = sw_txhdr->txq->hwq->id;
        __entry->txq_cred = sw_txhdr->txq->credits;
        //__entry->hwq_cred = sw_txhdr->txq->hwq->credits[RWNX_TXQ_POS_ID(sw_txhdr->txq)];
        __entry->flag = sw_txhdr->desc.host.flags;
        __entry->len = sw_txhdr->desc.host.packet_len;

        __entry->mu_info = 0;
                   ),

    TP_printk("%s skb=%p (len=%d) hw_queue=%s cred_txq=%d cred_hwq=%d %s flag=%s %s%s%s",
              __print_txq(__entry->tx_queue), __entry->skb, __entry->len,
              __print_hwq(__entry->hw_queue),
              __entry->txq_cred, __entry->hwq_cred,
              __print_mu_info(__entry->mu_info),
              __print_flags(__entry->flag, "|",
                            {TXU_CNTRL_RETRY, "RETRY"},
                            {TXU_CNTRL_MORE_DATA, "MOREDATA"},
                            {TXU_CNTRL_MGMT, "MGMT"},
                            {TXU_CNTRL_MGMT_NO_CCK, "NO_CCK"},
                            {TXU_CNTRL_MGMT_ROBUST, "ROBUST"},
                            {TXU_CNTRL_AMSDU, "AMSDU"},
                            {TXU_CNTRL_USE_4ADDR, "4ADDR"},
                            {TXU_CNTRL_EOSP, "EOSP"},
                            {TXU_CNTRL_MESH_FWD, "MESH_FWD"},
                            {TXU_CNTRL_TDLS, "TDLS"}),
              (__entry->push_flag & RWNX_PUSH_IMMEDIATE) ? "(IMMEDIATE)" : "",
              (!(__entry->flag & TXU_CNTRL_RETRY) &&
               (__entry->push_flag & RWNX_PUSH_RETRY)) ? "(SW_RETRY)" : "",
              __print_amsdu(__entry->pkt_cnt))
);


TRACE_EVENT(
    txq_queue_skb,
    TP_PROTO(struct sk_buff *skb, struct rwnx_txq *txq, bool retry),
    TP_ARGS(skb, txq, retry),
    TP_STRUCT__entry(
        __field(struct sk_buff *, skb)
        __field(u16, txq_idx)
        __field(s8, credit)
        __field(u16, q_len)
        __field(u16, q_len_retry)
        __field(bool, retry)
                     ),
    TP_fast_assign(
        __entry->skb = skb;
        __entry->txq_idx = txq->idx;
        __entry->credit = txq->credits;
        __entry->q_len = skb_queue_len(&txq->sk_list);
        __entry->q_len_retry = txq->nb_retry;
        __entry->retry = retry;
                   ),

    TP_printk("%s skb=%p retry=%d txq_credits=%d queue_len=%d (retry = %d)",
              __print_txq(__entry->txq_idx), __entry->skb, __entry->retry,
              __entry->credit, __entry->q_len, __entry->q_len_retry)
);



DECLARE_EVENT_CLASS(
    idx_template,
    TP_PROTO(u16 idx),
    TP_ARGS(idx),
    TP_STRUCT__entry(
        __field(u16, idx)
                     ),
    TP_fast_assign(
        __entry->idx = idx;
                   ),
    TP_printk("idx=%d", __entry->idx)
);


DEFINE_EVENT(idx_template, txq_vif_start,
             TP_PROTO(u16 idx),
             TP_ARGS(idx));

DEFINE_EVENT(idx_template, txq_vif_stop,
             TP_PROTO(u16 idx),
             TP_ARGS(idx));

TRACE_EVENT(
    process_hw_queue,
    TP_PROTO(struct rwnx_hwq *hwq),
    TP_ARGS(hwq),
    TP_STRUCT__entry(
        __field(u16, hwq)
        __array(u8, credits, CONFIG_USER_MAX)
                     ),
	TP_fast_assign(
        //int i;
        __entry->hwq = hwq->id;
        //for (i=0; i < CONFIG_USER_MAX; i ++)
        //    __entry->credits[i] = hwq->credits[i];
                   ),
    TP_printk("hw_queue=%s hw_credits=%s",
              __print_hwq(__entry->hwq), __print_hwq_cred(__entry->credits))
);

DECLARE_EVENT_CLASS(
    sta_idx_template,
    TP_PROTO(u16 idx),
    TP_ARGS(idx),
    TP_STRUCT__entry(
        __field(u16, idx)
                     ),
    TP_fast_assign(
        __entry->idx = idx;
                   ),
    TP_printk("%s", __print_sta(__entry->idx))
);

DEFINE_EVENT(sta_idx_template, txq_sta_start,
             TP_PROTO(u16 idx),
             TP_ARGS(idx));

DEFINE_EVENT(sta_idx_template, txq_sta_stop,
             TP_PROTO(u16 idx),
             TP_ARGS(idx));


DEFINE_EVENT(sta_idx_template, ps_disable,
             TP_PROTO(u16 idx),
             TP_ARGS(idx));


TRACE_EVENT(
    skb_confirm,
    TP_PROTO(struct sk_buff *skb, struct rwnx_txq *txq, struct rwnx_hwq *hwq,
             struct tx_cfm_tag *cfm
             ),

    TP_ARGS(skb, txq, hwq, cfm),

    TP_STRUCT__entry(
        __field(struct sk_buff *, skb)
        __field(u16, txq_idx)
        __field(u8, hw_queue)
        __array(u8, hw_credit, CONFIG_USER_MAX)
        __field(s8, sw_credit)
        __field(s8, sw_credit_up)
        __field(u8, ampdu_size)
        __field(u16, sn)
                     ),

    TP_fast_assign(
        //int i;
        __entry->skb = skb;
        __entry->txq_idx = txq->idx;
        __entry->hw_queue = hwq->id;
        //for (i = 0 ; i < CONFIG_USER_MAX ; i++)
        //    __entry->hw_credit[i] = hwq->credits[i];
        __entry->sw_credit = txq->credits;
        __entry->sw_credit_up = cfm->credits;
        __entry->ampdu_size = cfm->ampdu_size;
                   ),

    TP_printk("%s skb=%p hw_queue=%s, hw_credits=%s, txq_credits=%d (+%d)"
              " sn=%u ampdu=%d"
              , __print_txq(__entry->txq_idx), __entry->skb,
              __print_hwq(__entry->hw_queue),
              __print_hwq_cred(__entry->hw_credit),
               __entry->sw_credit, __entry->sw_credit_up
              , __entry->sn, __entry->ampdu_size
              )
);

TRACE_EVENT(
    credit_update,
    TP_PROTO(struct rwnx_txq *txq, s8_l cred_up),

    TP_ARGS(txq, cred_up),

    TP_STRUCT__entry(
        __field(struct sk_buff *, skb)
        __field(u16, txq_idx)
        __field(s8, sw_credit)
        __field(s8, sw_credit_up)
                     ),

    TP_fast_assign(
        __entry->txq_idx = txq->idx;
        __entry->sw_credit = txq->credits;
        __entry->sw_credit_up = cred_up;
                   ),

    TP_printk("%s txq_credits=%d (%+d)", __print_txq(__entry->txq_idx),
              __entry->sw_credit, __entry->sw_credit_up)
)


DECLARE_EVENT_CLASS(
    ps_template,
    TP_PROTO(struct rwnx_sta *sta),
    TP_ARGS(sta),
    TP_STRUCT__entry(
        __field(u16, idx)
        __field(u16, ready_ps)
        __field(u16, sp_ps)
        __field(u16, ready_uapsd)
        __field(u16, sp_uapsd)
                     ),
    TP_fast_assign(
        __entry->idx  = sta->sta_idx;
        __entry->ready_ps = sta->ps.pkt_ready[LEGACY_PS_ID];
        __entry->sp_ps = sta->ps.sp_cnt[LEGACY_PS_ID];
        __entry->ready_uapsd = sta->ps.pkt_ready[UAPSD_ID];
        __entry->sp_uapsd = sta->ps.sp_cnt[UAPSD_ID];
                   ),

    TP_printk("%s [PS] ready=%d sp=%d [UAPSD] ready=%d sp=%d",
              __print_sta(__entry->idx), __entry->ready_ps, __entry->sp_ps,
              __entry->ready_uapsd, __entry->sp_uapsd)
);

DEFINE_EVENT(ps_template, ps_queue,
             TP_PROTO(struct rwnx_sta *sta),
             TP_ARGS(sta));

DEFINE_EVENT(ps_template, ps_push,
             TP_PROTO(struct rwnx_sta *sta),
             TP_ARGS(sta));

DEFINE_EVENT(ps_template, ps_enable,
             TP_PROTO(struct rwnx_sta *sta),
             TP_ARGS(sta));

TRACE_EVENT(
    ps_traffic_update,
    TP_PROTO(u16 sta_idx, u8 traffic, bool uapsd),

    TP_ARGS(sta_idx, traffic, uapsd),

    TP_STRUCT__entry(
        __field(u16, sta_idx)
        __field(u8, traffic)
        __field(bool, uapsd)
                     ),

    TP_fast_assign(
        __entry->sta_idx = sta_idx;
        __entry->traffic = traffic;
        __entry->uapsd = uapsd;
                   ),

    TP_printk("%s %s%s traffic available ", __print_sta(__entry->sta_idx),
              __entry->traffic ? "" : "no more ",
              __entry->uapsd ? "U-APSD" : "legacy PS")
);

TRACE_EVENT(
    ps_traffic_req,
    TP_PROTO(struct rwnx_sta *sta, u16 pkt_req, u8 ps_id),
    TP_ARGS(sta, pkt_req, ps_id),
    TP_STRUCT__entry(
        __field(u16, idx)
        __field(u16, pkt_req)
        __field(u8, ps_id)
        __field(u16, ready)
        __field(u16, sp)
                     ),
    TP_fast_assign(
        __entry->idx  = sta->sta_idx;
        __entry->pkt_req  = pkt_req;
        __entry->ps_id  = ps_id;
        __entry->ready = sta->ps.pkt_ready[ps_id];
        __entry->sp = sta->ps.sp_cnt[ps_id];
                   ),

    TP_printk("%s %s traffic request %d pkt (ready=%d, sp=%d)",
              __print_sta(__entry->idx),
              __entry->ps_id == UAPSD_ID ? "U-APSD" : "legacy PS" ,
              __entry->pkt_req, __entry->ready, __entry->sp)
);





/*****************************************************************************
 * TRACE functions for MESH
 ****************************************************************************/
DECLARE_EVENT_CLASS(
    mesh_path_template,
    TP_PROTO(struct rwnx_mesh_path *mesh_path),
    TP_ARGS(mesh_path),
    TP_STRUCT__entry(
        __field(u8, idx)
        __field(u8, next_hop_sta)
        __array(u8, tgt_mac, ETH_ALEN)
                     ),

    TP_fast_assign(
        __entry->idx = mesh_path->path_idx;
        memcpy(__entry->tgt_mac, &mesh_path->tgt_mac_addr, ETH_ALEN);
        if (mesh_path->p_nhop_sta)
            __entry->next_hop_sta = mesh_path->p_nhop_sta->sta_idx;
        else
            __entry->next_hop_sta = 0xff;
                   ),

    TP_printk("Mpath(%d): target=%pM next_hop=STA-%d",
              __entry->idx, __entry->tgt_mac, __entry->next_hop_sta)
);

DEFINE_EVENT(mesh_path_template, mesh_create_path,
             TP_PROTO(struct rwnx_mesh_path *mesh_path),
             TP_ARGS(mesh_path));

DEFINE_EVENT(mesh_path_template, mesh_delete_path,
             TP_PROTO(struct rwnx_mesh_path *mesh_path),
             TP_ARGS(mesh_path));

DEFINE_EVENT(mesh_path_template, mesh_update_path,
             TP_PROTO(struct rwnx_mesh_path *mesh_path),
             TP_ARGS(mesh_path));


/*****************************************************************************
 * TRACE functions for RADAR
 ****************************************************************************/
TRACE_EVENT(
    radar_pulse,
    TP_PROTO(u8 chain, struct radar_pulse *pulse),
    TP_ARGS(chain, pulse),
    TP_STRUCT__entry(
        __field(u8, chain)
        __field(s16, freq)
        __field(u16, pri)
        __field(u8, len)
        __field(u8, fom)
                     ),
    TP_fast_assign(
        __entry->freq = pulse->freq * 2;
        __entry->len = pulse->len * 2;
        __entry->fom = pulse->fom * 6;
        __entry->pri = pulse->rep;
        __entry->chain = chain;
                   ),

    TP_printk("%s: PRI=%.5d LEN=%.3d FOM=%.2d%% freq=%dMHz ",
              __print_symbolic(__entry->chain,
                               {RWNX_RADAR_RIU, "RIU"},
                               {RWNX_RADAR_FCU, "FCU"}),
              __entry->pri, __entry->len, __entry->fom, __entry->freq)
            );

TRACE_EVENT(
    radar_detected,
    TP_PROTO(u8 chain, u8 region, s16 freq, u8 type, u16 pri),
    TP_ARGS(chain, region, freq, type, pri),
    TP_STRUCT__entry(
        __field(u8, chain)
        __field(u8, region)
        __field(s16, freq)
        __field(u8, type)
        __field(u16, pri)
                     ),
    TP_fast_assign(
        __entry->chain = chain;
        __entry->region = region;
        __entry->freq = freq;
        __entry->type = type;
        __entry->pri = pri;
                   ),
    TP_printk("%s: region=%s type=%d freq=%dMHz (pri=%dus)",
              __print_symbolic(__entry->chain,
                               {RWNX_RADAR_RIU, "RIU"},
                               {RWNX_RADAR_FCU, "FCU"}),
              __print_symbolic(__entry->region,
                               {NL80211_DFS_UNSET, "UNSET"},
                               {NL80211_DFS_FCC, "FCC"},
                               {NL80211_DFS_ETSI, "ETSI"},
                               {NL80211_DFS_JP, "JP"}),
              __entry->type, __entry->freq, __entry->pri)
);

TRACE_EVENT(
    radar_set_region,
    TP_PROTO(u8 region),
    TP_ARGS(region),
    TP_STRUCT__entry(
        __field(u8, region)
                     ),
    TP_fast_assign(
        __entry->region = region;
                   ),
    TP_printk("region=%s",
              __print_symbolic(__entry->region,
                               {NL80211_DFS_UNSET, "UNSET"},
                               {NL80211_DFS_FCC, "FCC"},
                               {NL80211_DFS_ETSI, "ETSI"},
                               {NL80211_DFS_JP, "JP"}))
);

TRACE_EVENT(
    radar_enable_detection,
    TP_PROTO(u8 region, u8 enable, u8 chain),
    TP_ARGS(region, enable, chain),
    TP_STRUCT__entry(
        __field(u8, region)
        __field(u8, chain)
        __field(u8, enable)
                     ),
    TP_fast_assign(
        __entry->chain = chain;
        __entry->enable = enable;
        __entry->region = region;
                   ),
    TP_printk("%s: %s radar detection %s",
               __print_symbolic(__entry->chain,
                               {RWNX_RADAR_RIU, "RIU"},
                               {RWNX_RADAR_FCU, "FCU"}),
              __print_symbolic(__entry->enable,
                               {RWNX_RADAR_DETECT_DISABLE, "Disable"},
                               {RWNX_RADAR_DETECT_ENABLE, "Enable (no report)"},
                               {RWNX_RADAR_DETECT_REPORT, "Enable"}),
              __entry->enable == RWNX_RADAR_DETECT_DISABLE ? "" :
              __print_symbolic(__entry->region,
                               {NL80211_DFS_UNSET, "UNSET"},
                               {NL80211_DFS_FCC, "FCC"},
                               {NL80211_DFS_ETSI, "ETSI"},
                               {NL80211_DFS_JP, "JP"}))
);

/*****************************************************************************
 * TRACE functions for IPC message
 ****************************************************************************/
#include "rwnx_strs.h"

DECLARE_EVENT_CLASS(
    ipc_msg_template,
    TP_PROTO(u16 id),
    TP_ARGS(id),
    TP_STRUCT__entry(
        __field(u16, id)
                     ),
    TP_fast_assign(
        __entry->id  = id;
                   ),

    TP_printk("%s (%d - %d)", RWNX_ID2STR(__entry->id),
              MSG_T(__entry->id), MSG_I(__entry->id))
);

DEFINE_EVENT(ipc_msg_template, msg_send,
             TP_PROTO(u16 id),
             TP_ARGS(id));

DEFINE_EVENT(ipc_msg_template, msg_recv,
             TP_PROTO(u16 id),
             TP_ARGS(id));



#endif /* !defined(_RWNX_EVENTS_H) || defined(TRACE_HEADER_MULTI_READ) */

#undef TRACE_INCLUDE_PATH
#undef TRACE_INCLUDE_FILE
#define TRACE_INCLUDE_PATH .
#define TRACE_INCLUDE_FILE rwnx_events
#include <trace/define_trace.h>
