/**
 * Copyright (C) 2018-2026 AICSemi Ltd.
 *
 * All Rights Reserved
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * aic_chip_desc platform data implementation.
 */

#include "aic_chip_desc.h"

#ifdef AIC_FEATURE_BT
#define AIC_BT_SUPPORT_DFLT     1
#else
#define AIC_BT_SUPPORT_DFLT     0
#endif
#if defined(CONFIG_AIC8800DC_H) && defined(AIC_FEATURE_BT)
#define AIC_BT_SUPPORT_DC       1
#else
#define AIC_BT_SUPPORT_DC       0
#endif

static const struct aic_chip_desc aic_chip_desc_table[] =
{
    {
        .chipid             = AIC_CHIP_ID_8801,
        .tx_hdr_crc8        = 0,
        .sdio_fc_reg_mask   = 1,
        .func_flag_tx_init  = 1,
        .sdio_wakeup_val    = 0x01,
        .sdio_sleep_ack_poll = 1,
        .sdio_misc_int_path = 0,
        .sdio_intmaskf2_decode = 0,
        .msgcfm_poll_path   = 1,
        .msg_fc_bypass      = 0,
        .sta_info_more_info = 0,
        .supports_5g        = 0,
        .bt_support         = 0,
    },
    {
        .chipid             = AIC_CHIP_ID_8800DC,
        .tx_hdr_crc8        = 0,
        .sdio_fc_reg_mask   = 1,
        .func_flag_tx_init  = 1,
        .sdio_wakeup_val    = 0x01,
        .sdio_sleep_ack_poll = 1,
        .sdio_misc_int_path = 0,
        .sdio_intmaskf2_decode = 0,
        .msgcfm_poll_path   = 0,
        .msg_fc_bypass      = 0,
        .sta_info_more_info = 0,
        .supports_5g        = 0,
        .bt_support         = AIC_BT_SUPPORT_DC,
    },
    {
        .chipid             = AIC_CHIP_ID_8800DW,
        .tx_hdr_crc8        = 0,
        .sdio_fc_reg_mask   = 1,
        .func_flag_tx_init  = 1,
        .sdio_wakeup_val    = 0x01,
        .sdio_sleep_ack_poll = 1,
        .sdio_misc_int_path = 0,
        .sdio_intmaskf2_decode = 0,
        .msgcfm_poll_path   = 0,
        .msg_fc_bypass      = 0,
        .sta_info_more_info = 0,
        .supports_5g        = 0,
        .bt_support         = 0,
    },
    {
        .chipid             = AIC_CHIP_ID_8800D80,
        .tx_hdr_crc8        = 1,
        .sdio_fc_reg_mask   = 0,
        .func_flag_tx_init  = 0,
        .sdio_wakeup_val    = 0x11,
        .sdio_sleep_ack_poll = 0,
        .sdio_misc_int_path = 1,
        .sdio_intmaskf2_decode = 1,
        .msgcfm_poll_path   = 0,
        .msg_fc_bypass      = 0,
        .sta_info_more_info = 1,
        .supports_5g        = 1,
        .bt_support         = AIC_BT_SUPPORT_DFLT,
    },
    {
        .chipid             = AIC_CHIP_ID_8800D80N,
        .tx_hdr_crc8        = 1,
        .sdio_fc_reg_mask   = 0,
        .func_flag_tx_init  = 0,
        .sdio_wakeup_val    = 0x11,
        .sdio_sleep_ack_poll = 0,
        .sdio_misc_int_path = 1,
        .sdio_intmaskf2_decode = 1,
        .msgcfm_poll_path   = 0,
        .msg_fc_bypass      = 1,
        .sta_info_more_info = 1,
        .supports_5g        = 1,
        .bt_support         = AIC_BT_SUPPORT_DFLT,
    },
    {
        .chipid             = AIC_CHIP_ID_8800DLN,
        .tx_hdr_crc8        = 1,
        .sdio_fc_reg_mask   = 0,
        .func_flag_tx_init  = 0,
        .sdio_wakeup_val    = 0x11,
        .sdio_sleep_ack_poll = 0,
        .sdio_misc_int_path = 1,
        .sdio_intmaskf2_decode = 1,
        .msgcfm_poll_path   = 0,
        .msg_fc_bypass      = 1,
        .sta_info_more_info = 0,
        .supports_5g        = 0,
        .bt_support         = 0,
    },
    {
        .chipid             = AIC_CHIP_ID_8800D80X2,
        .tx_hdr_crc8        = 1,
        .sdio_fc_reg_mask   = 0,
        .func_flag_tx_init  = 0,
        .sdio_wakeup_val    = 0x11,
        .sdio_sleep_ack_poll = 0,
        .sdio_misc_int_path = 1,
        .sdio_intmaskf2_decode = 1,
        .msgcfm_poll_path   = 0,
        .msg_fc_bypass      = 0,
        .sta_info_more_info = 0,
        .supports_5g        = 1,
        .bt_support         = AIC_BT_SUPPORT_DFLT,
    },
};

const struct aic_chip_desc *aic_chip_desc_lookup(uint16_t chipid)
{
    uint16_t i;

    for (i = 0; i < sizeof(aic_chip_desc_table) / sizeof(aic_chip_desc_table[0]); i++)
    {
        if (aic_chip_desc_table[i].chipid == chipid)
        {
            return &aic_chip_desc_table[i];
        }
    }
    return NULL;
}
