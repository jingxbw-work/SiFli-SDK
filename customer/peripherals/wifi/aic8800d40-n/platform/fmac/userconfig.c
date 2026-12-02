/*
 * Copyright (C) 2018-2020 AICSemi Ltd.
 *
 * All Rights Reserved
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "userconfig.h"

//8800D userconfig drop
aic_nvram_info_t aic_nvram_info =
{
    .txpwr_idx = {
        .enable           = 1,
        .dsss             = 9,
        .ofdmlowrate_2g4  = 10,
        .ofdm64qam_2g4    = 10,
        .ofdm256qam_2g4   = 9,
        .ofdm1024qam_2g4  = 8,
        .ofdmlowrate_5g   = 11,
        .ofdm64qam_5g     = 9,
        .ofdm256qam_5g    = 9,
        .ofdm1024qam_5g   = 9
    },
    .txpwr_ofst = {
        .enable       = 1,
        .chan_1_4     = 0,
        .chan_5_9     = 0,
        .chan_10_13   = 0,
        .chan_36_64   = 3,
        .chan_100_120 = -15,
        .chan_122_140 = -7,
        .chan_142_165 = 3,
    },
    .xtal_cap = {
        .enable        = 0,
        .xtal_cap      = 24,
        .xtal_cap_fine = 31,
    },
};

aic_userconfig_info_t aic_userconfig_info =
{
    //8800D userconfig
    .txpwr_lvl = {
        .enable           = 1,
        .dsss             = 17,
        .ofdmlowrate_2g4  = 15,
        .ofdm64qam_2g4    = 14,
        .ofdm256qam_2g4   = 13,
        .ofdm1024qam_2g4  = 13,
        .ofdmlowrate_5g   = 15,
        .ofdm64qam_5g     = 14,
        .ofdm256qam_5g    = 13,
        .ofdm1024qam_5g   = 13
    },
    //8800DCDW userconfig
    .txpwr_lvl_v2 = {
        .enable             = 1,
        .pwrlvl_11b_11ag_2g4 =
        //1M,   2M,   5M5,  11M,  6M,   9M,   12M,  18M,  24M,  36M,  48M,  54M
        { 18,   18,   18,   18,   18,   18,   18,   18,   18,   18,   16,   16},
        .pwrlvl_11n_11ac_2g4 =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9
        { 18,   18,   18,   18,   18,   18,   16,   16,   16,   16},
        .pwrlvl_11ax_2g4 =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9, MCS10,MCS11
        { 18,   18,   18,   18,   18,   18,   16,   16,   16,   16,   15,   15},
    },
    //8800D40D80 userconfig
#if defined(CONFIG_AIC8800D80N)
    .txpwr_lvl_v3 = {  // D80N/D40-N: capped at 15 dBm for 600mA PMIC + rf_cal_cfg bypass 13~15
        .enable             = 1,
        .pwrlvl_11b_11ag_2g4 =
        //1M,   2M,   5M5,  11M,  6M,   9M,   12M,  18M,  24M,  36M,  48M,  54M
        { 15,   15,   15,   15,   15,   15,   15,   15,   15,   15,   14,   14},
        .pwrlvl_11n_11ac_2g4 =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9
        { 15,   15,   15,   15,   14,   14,   14,   14,   13,   13},
        .pwrlvl_11ax_2g4 =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9, MCS10,MCS11
        { 15,   15,   15,   15,   14,   14,   14,   14,   13,   13,   12,   12},
        .pwrlvl_11a_5g =
        //NA,   NA,   NA,   NA,   6M,   9M,   12M,  18M,  24M,  36M,  48M,  54M
        { 0x80, 0x80, 0x80, 0x80, 15,   15,   15,   15,   15,   15,   15,   14},
        .pwrlvl_11n_11ac_5g =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9
        { 15,   15,   15,   15,   14,   14,   14,   13,   12,   12},
        .pwrlvl_11ax_5g =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9, MCS10,MCS11
        { 15,   15,   15,   15,   14,   14,   14,   13,   12,   12,   11,   11},
    },
#else
    .txpwr_lvl_v3 = {
        .enable             = 1,
        .pwrlvl_11b_11ag_2g4 =
        //1M,   2M,   5M5,  11M,  6M,   9M,   12M,  18M,  24M,  36M,  48M,  54M
        { 18,   18,   18,   18,   18,   18,   18,   18,   16,   16,   15,   15},
        .pwrlvl_11n_11ac_2g4 =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9
        { 18,   18,   18,   18,   16,   16,   15,   15,   14,   14},
        .pwrlvl_11ax_2g4 =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9, MCS10,MCS11
        { 18,   18,   18,   18,   16,   16,   15,   15,   14,   14,   13,   13},
        .pwrlvl_11a_5g =
        //NA,   NA,   NA,   NA,   6M,   9M,   12M,  18M,  24M,  36M,  48M,  54M
        { 0x80, 0x80, 0x80, 0x80, 18,   18,   18,   18,   16,   16,   15,   15},
        .pwrlvl_11n_11ac_5g =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9
        { 18,   18,   18,   18,   16,   16,   15,   15,   14,   14},
        .pwrlvl_11ax_5g =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9, MCS10,MCS11
        { 18,   18,   18,   18,   16,   16,   14,   14,   13,   13,   12,   12},
    },
#endif
#if defined(CONFIG_AIC8800D80X2)
    .txpwr_lvl_v4 = {  // D80X2: matches Linux aic_userconfig_8800d80x2.txt
        .enable             = 1,
        .pwrlvl_11b_11ag_2g4 =
        //1M,   2M,   5M5,  11M,  6M,   9M,   12M,  18M,  24M,  36M,  48M,  54M
        { 18,   18,   18,   18,   18,   18,   18,   18,   16,   16,   15,   15},
        .pwrlvl_11n_11ac_2g4 =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9
        { 18,   18,   18,   18,   16,   16,   15,   15,   14,   14},
        .pwrlvl_11ax_2g4 =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9, MCS10,MCS11
        { 18,   18,   18,   18,   16,   16,   15,   15,   14,   14,   13,   13},
        .pwrlvl_11a_5g =
        //6M,   9M,   12M,  18M,  24M,  36M,  48M,  54M
        { 18,   18,   18,   18,   16,   16,   15,   15},
        .pwrlvl_11n_11ac_5g =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9
        { 18,   18,   18,   18,   16,   16,   15,   15,   14,   14},
        .pwrlvl_11ax_5g =
        //MCS0, MCS1, MCS2, MCS3, MCS4, MCS5, MCS6, MCS7, MCS8, MCS9, MCS10,MCS11
        { 18,   18,   18,   18,   16,   16,   14,   14,   13,   13,   12,   12},
        .pwrlvl_11a_6g = { 0, 0, 0, 0, 0, 0, 0, 0 },
        .pwrlvl_11n_11ac_6g = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        .pwrlvl_11ax_6g = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    },
#endif
    //8800DCDW
    .txpwr_ofst = {
        .enable       = 0,
        .chan_1_4     = 0,
        .chan_5_9     = 0,
        .chan_10_13   = 0,
        .chan_36_64   = 0,
        .chan_100_120 = 0,
        .chan_122_140 = 0,
        .chan_142_165 = 0,
    },
    //8800D40D80
    .txpwr_ofst2x = {
        .enable       = 0,
        .pwrofst2x_tbl_2g4 =
        {
            // ch1-4, ch5-9, ch10-13
            {   0,    0,    0   }, // 11b
            {   0,    0,    0   }, // ofdm_highrate
            {   0,    0,    0   }, // ofdm_lowrate
        },
        .pwrofst2x_tbl_5g =
        {
            // ch42,  ch58, ch106,ch122,ch138,ch155
            {   0,    0,    0,    0,    0,    0   }, // ofdm_lowrate
            {   0,    0,    0,    0,    0,    0   }, // ofdm_highrate
            {   0,    0,    0,    0,    0,    0   }, // ofdm_midrate
        },
    },
    //8800D80X2 (matches Linux aic_userconfig_8800d80x2.txt: ofst_enable=0)
    .txpwr_ofst2x_v2 = {
        .enable       = 0,
        .pwrofst_flags = 0,
        .pwrofst2x_tbl_2g4_ant0 = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } },
        .pwrofst2x_tbl_2g4_ant1 = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } },
        .pwrofst2x_tbl_5g_ant0 =
        {
            // ch42,  ch58, ch106,ch122,ch138,ch155
            {   0,    0,    0   },
            {   0,    0,    0   },
            {   0,    0,    0   },
            {   0,    0,    0   },
            {   0,    0,    0   },
            {   0,    0,    0   },
        },
        .pwrofst2x_tbl_5g_ant1 =
        {
            // ch42,  ch58, ch106,ch122,ch138,ch155
            {   0,    0,    0   },
            {   0,    0,    0   },
            {   0,    0,    0   },
            {   0,    0,    0   },
            {   0,    0,    0   },
            {   0,    0,    0   },
        },
        .pwrofst2x_tbl_6g_ant0 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        .pwrofst2x_tbl_6g_ant1 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    },
    //8800DCDWD40D80
    .xtal_cap = {
        .enable        = 0,
        .xtal_cap      = 24,
        .xtal_cap_fine = 31,
    },
};

/* WiFi settings patch table (applied to chip SRAM g_wifi_settings before D80N CALIB) */
#if defined(CONFIG_AIC8800D80) || defined(CONFIG_AIC8800D80N)
const uint8_t aic_wifi_patch_enable = 1;
const aic_wifi_patch_entry_t aic_wifi_patch_tbl[] = {
    {0x01c, 30000},  /* scan_active_duration, 30ms */
    {0x020, 100000}, /* scan_passive_duration, 100ms */
#if defined(CONFIG_AIC8800D80N)
    /* user_ext_flags: bit0=USER_PWROFST_COVER_CALIB_FLAG | bit8=USER_PWR_CAL_DISABLE_FLAG
     * Skips pwr_cal sweep (27 pulses up to 0.91A/0.99A on U02C) while keeping DPD/LOF/DC/IQ/IPA. */
    {0x017c, 0x00000101},
    /* Verified on U02C/gefb5b4e (ws_orig base=0x00110178):
     *   0x0198..0x01A4 = 0xFFFFFFFF, 0x01A8 = 0x0001FFFF (0x01AA=0x01 preserved!)
     * Bypass analog gain steps 10~15 during DPD/LOF calib (0x03FF / 0x03):
     *   2.4G: keeps grp1={3,7,9} (0x0288), grp2={9} (0x0200), LOF={9}; cuts step 11 (955mA/780mA).
     *   5G  : keeps grp0/2={8} (0x0100), grp1={4,8} (0x0110), LOF={8}; cuts steps 10/12/13. */
    {0x0198, 0x03FF03FF},
    {0x019C, 0x03FF03FF},
    {0x01A0, 0x03FF03FF},
    {0x01A4, 0x03030303},
    {0x01A8, 0x00010303},
#endif
#if defined(CONFIG_AIC8800D80N_U02C)
    /* U02C (gefb5b4e): ROM WFCalib does not apply rf_cal_cfg (0x0198..0x01A8)
     * onto dpd_bitmask_tbl[7][3] at SRAM 0x00124E14 (copied by cinit in Stage 1,
     * stride 0x4F0, ws_base=0x00110178). Patch 0x00124E14 directly (&= 0xF03F03FF,
     * keep analog steps 0~9, bypass steps 10~15 for both 2.4G and 5G). */
#define U02C_DPD_OFF(ch, grp) ((0x00124E14U + (ch) * 0x4F0U + (grp) * 4U) - 0x00110178U)
    /* 2.4 GHz (ch[0]): grp1 0x82A32A88->0x80230288, grp2 0x80A30A00->0x80230200 */
    {U02C_DPD_OFF(0, 1), 0x80230288},
    {U02C_DPD_OFF(0, 2), 0x80230200},
    /* 5 GHz (ch[1..6]): grp0/2 0x83133500->0x80130100, grp1 0x81531510->0x80130110 */
    {U02C_DPD_OFF(1, 0), 0x80130100}, {U02C_DPD_OFF(1, 1), 0x80130110}, {U02C_DPD_OFF(1, 2), 0x80130100},
    {U02C_DPD_OFF(2, 0), 0x80130100}, {U02C_DPD_OFF(2, 1), 0x80130110}, {U02C_DPD_OFF(2, 2), 0x80130100},
    {U02C_DPD_OFF(3, 0), 0x80130100}, {U02C_DPD_OFF(3, 1), 0x80130110}, {U02C_DPD_OFF(3, 2), 0x80130100},
    {U02C_DPD_OFF(4, 0), 0x80130100}, {U02C_DPD_OFF(4, 1), 0x80130110}, {U02C_DPD_OFF(4, 2), 0x80130100},
    {U02C_DPD_OFF(5, 0), 0x80130100}, {U02C_DPD_OFF(5, 1), 0x80130110}, {U02C_DPD_OFF(5, 2), 0x80130100},
    {U02C_DPD_OFF(6, 0), 0x80130100}, {U02C_DPD_OFF(6, 1), 0x80130110}, {U02C_DPD_OFF(6, 2), 0x80130100},
#undef U02C_DPD_OFF
#endif
};
#else
const uint8_t aic_wifi_patch_enable = 0;
const aic_wifi_patch_entry_t aic_wifi_patch_tbl[] = {
    {0x000, 0},
};
#endif

const uint32_t aic_wifi_patch_tbl_num =
    sizeof(aic_wifi_patch_tbl) / sizeof(aic_wifi_patch_tbl[0]);

/* DL-N defaults required by unified host library */
#include "aic_dln_config.h"
const struct aic_dln_rf_config aic_dln_rf = {
    .level_enable = 1,
    .legacy = {18,18,18,18,18,18,18,18,16,16,15,15},
    .ht = {18,18,18,18,16,16,15,15,14,14},
    .he = {18,18,18,18,16,16,15,15,14,14,13,13},
    .adjustment_enable = 0,
    .offset_enable = 0,
};

//bt param config
/* BT antenna mode — matches the Linux SDIO baseline (aic8800_bsp/aic_bsp_driver.c + aic_bsp_driver.h):
 *   D80 / D80N / D80X2 : COANT (AICBT_BTMODE_DEFAULT_8800d80* = BT_ONLY_COANT)
 *   DC / DW            : COMBO (fixed BT_WIFI_COMBO in the driver)
 * If misconfigured, the stack still starts but nothing is received over the air
 * (phones cannot find BLE advertisements / BT does not work). */
#if defined(CONFIG_AIC8800D80) || defined(CONFIG_AIC8800D80N) || \
    defined(CONFIG_AIC8800D80X2)
    #define AICBTU_BTMODE_DEFAULT   AICBTU_BTMODE_BT_ONLY_COANT
#else
    #define AICBTU_BTMODE_DEFAULT   AICBTU_BTMODE_BT_WIFI_COMBO
#endif

aicbt_user_info_t aicbt_user_info =
{
#if defined(AIC_HCI_OVER_SDIO)
    /* Mailbox HCI: BT only usable together with the WiFi firmware. */
    .btmode        = AICBTU_BTMODE_DEFAULT,
    .btport        = AICBTU_BTPORT_MB,
#else
    .btmode        = AICBTU_BTMODE_DEFAULT,
    .btport        = AICBTU_BTPORT_UART,
#endif
    .uart_baud     = AICBTU_UART_BAUD_921600,
    .uart_flowctrl = AICBTU_UART_FLOWCTRL_DISABLE,
    .lpm_enable    = 0,
    .txpwr_lvl     = 0x00006f2f,
    .enable        = 1
};





