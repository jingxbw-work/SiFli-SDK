/*
 * Copyright (C) 2018-2024 AICSemi Ltd.
 *
 * All Rights Reserved
 */

#ifndef _WIFI_API_H_
#define _WIFI_API_H_

#include "aic_co_list.h"
#include "userconfig.h"
#include "wifi_def.h"
#include "wifi_driver_event.h"
#include "aic_cfg.h"

#define MACADDR_LEN 6
struct macaddr
{
    uint16_t array[MACADDR_LEN/2];
};

struct aic_sta_info
{
    struct aic_co_list_hdr list_hdr;
    uint8_t inst_nbr;
    uint8_t staid;
    bool valid;
    struct macaddr mac_addr;
    uint32_t last_active_time_us;
};

#define MAX_CHANNELS    14 // 2.4G
typedef struct _aic_config_scan_chan
{
    uint16_t action;
    uint16_t band;
    uint16_t total_chan;
    uint8_t  chan_num[MAX_CHANNELS];
} aic_config_scan_chan;

/* 监管域信道规则: 从 first_chan 起 chan_cnt 个信道, 步进 2.4G=1 / 5G=4
 * (band 由 first_chan 判定: <=14 为 2.4G)。
 * flags: bit0=CHAN_NO_IR(禁发射), bit2=CHAN_RADAR(DFS 雷达信道) */
typedef struct _aic_wifi_regrule
{
    uint8_t first_chan;
    uint8_t chan_cnt;
    int8_t  power;
    uint8_t flags;
} aic_wifi_regrule_t;

/* 监管域 (国家码 + 规则表), 布局与 host 内部 wifi_regdom_t 对齐 */
typedef struct _aic_wifi_regdom
{
    char cc[3];                    /* 国家码 (2 字符 + '\0') */
    uint8_t reg_rules_cnt;         /* 规则数 1~6 */
    aic_wifi_regrule_t reg_rules_arr[6];
} aic_wifi_regdom_t;

#define MAX_AP_COUNT 64

/* SSID 最大 32 字节 (802.11) + 1 字节 '\0' 结尾符 */
#define WIFI_MAX_SSID_LEN 32

/* 扫描 AP 认证/加密方式 (@ref wifi_ap_info_t.auth_mode) */
typedef enum {
    AIC_WIFI_AUTH_NONE = 0,     /* 开放系统 (无加密) */
    AIC_WIFI_AUTH_WEP,          /* 共享密钥 (WEP) */
    AIC_WIFI_AUTH_WPA_PSK,      /* WPA-PSK */
    AIC_WIFI_AUTH_WPA2_PSK,     /* WPA2-PSK */
    AIC_WIFI_AUTH_WPA3_SAE,     /* WPA3-SAE */
    AIC_WIFI_AUTH_WPA2_WPA3,    /* WPA2/WPA3 混合 (PSK+SAE) */
    AIC_WIFI_AUTH_OTHER,        /* 802.1X 企业级/其他 */
} aic_wifi_auth_mode_e;

typedef struct wifi_ap_info {
    unsigned char   ssid[WIFI_MAX_SSID_LEN + 1];    /* SSID, 恒以 '\0' 结尾; 隐藏 AP 填占位符 */
    unsigned char   ssid_len;                       /* SSID 实际字节数, 隐藏 AP = 0 */
    unsigned char   bssid[6];
    unsigned int    channel;
    unsigned int    rssi;
    unsigned char   auth_mode;                      /* 认证/加密方式 @ref aic_wifi_auth_mode_e */
} wifi_ap_info_t;

typedef struct _wifi_ap_list
{
    unsigned short  ap_count;
    wifi_ap_info_t ap_info[MAX_AP_COUNT];
} wifi_ap_list_t;

/* STA 已连接 AP 信息 (aic_wifi_get_sta_connected_ap_info 返回此结构)
 * 本结构为 platform 侧可见的副本; 内部依赖 host 的类型均以本地相同布局重定义,
 * 避免 platform 编译时引用 host 头文件。 */
struct aic_connected_ap_info_t
{
    /// SSID
    uint8_t ssid[32];

    /// BSSID (6 字节, 等价 host struct mac_addr)
    uint8_t bssid[6];

    /// Frequency of the operational channel in Hz
    uint16_t freq;

    uint8_t width;

    uint8_t band;

    // 0:bg, 1:n/ac, 2:ax
    uint8_t format;

    // unit: bps
    uint32_t max_rate;
    /// Supported AKM (bit-field of @ref mac_akm_suite)
    uint32_t akm;
    /// Group cipher (bit-field of @ref mac_cipher_suite)
    uint16_t group_cipher;
    /// Pairwise cipher (bit-field of @ref mac_cipher_suite)
    uint16_t pairwise_cipher;
};

struct aic_mm_set_acs_txop_req
{
    uint32_t hwconfig_id;
    uint16_t txop_bk;
    uint16_t txop_be;
    uint16_t txop_vi;
    uint16_t txop_vo;
};

struct aic_mm_set_channel_access_req
{
    uint32_t hwconfig_id;
    uint32_t edca[4];
    uint8_t  vif_idx;
    uint8_t  retry_cnt;
    uint8_t  rts_en;
    uint8_t  long_nav_en;
    uint8_t  cfe_en;
    uint8_t  rc_retry_cnt[3];
    int8_t  ccademod_th;
};

struct aic_mm_set_cca_threshold_req
{
    uint32_t hwconfig_id;
    uint8_t  auto_cca_en;
    int8_t  cca20p_rise_th;
    int8_t  cca20s_rise_th;
    int8_t  cca20p_fall_th;
    int8_t  cca20s_fall_th;
};

typedef enum aic_wifi_mac_status    {
    WIFI_STA_STATUS_DISCONNECTED,
    WIFI_STA_STATUS_CONNECTED,
} aic_wifi_mac_status_e;

typedef void (*aic_wifi_status_get_func)(aic_wifi_mac_status_e st);

/* wpa 状态机 old/new 状态透传回调 (独立一套, 应用/平台层选择实现):
 * host 侧 wpas_notify_state_changed 每次状态迁移透传原始状态对,
 * 状态值即 wpa_supplicant wpa_states 枚举 (DISCONNECTED=0 ... COMPLETED=8),
 * 组合判断由实现方自行完成。
 * reason 为最近一次 802.11 断开原因码 (EVENT_DISASSOC/DEAUTH 存入,
 * 仅 new_state=DISCONNECTED(0) 时有语义, 其余状态为残留值)。 */
typedef void (*aic_wifi_wpa_state_notify_func)(int old_state, int new_state, int reason);

/* 读取芯片信息 (chipid 等, 填充到 info 指向的缓冲区, 大小见芯片手册约定) */
void aic_get_chip_info(uint8_t* info);

/* 返回 FW 版本字符串 (指向驱动内部静态缓冲, 勿释放/修改) */
uint8_t *aic_get_fw_ver(void);

/* 单库模式: 恒声明, 运行时按 chipid 判断是否支持 (仅 DC/DW 有效, 其余返回 0) */
uint32_t aic_get_dpd_result(void);

/* 拷贝驱动软件版本串到 ver (格式 "NV1.1.6 STA AP P2P g<hash> <date>",
 * 含基准驱动 git hash/日期; ver 缓冲建议 >= 40 字节) */
void aic_wifi_sw_version(char *ver);

/* 适配测试标志写/读 (内部调试用) */
void aic_set_adap_test(int value);
int aic_get_adap_test(void);
void aic_set_fwlog_test(int value); /* 仅 DC/DW: shut 流程置位, set_stack_start.fwtrace_redir 生效一次 */
int aic_get_fwlog_test(void);

/* WiFi 驱动初始化: 总线/固件加载/驱动任务创建
 * mode: WIFI_MODE_* 初始工作模式; param: 平台私有参数透传
 * return: >=0 成功 (net_id, 供 netif 层关联), -1 失败 */
int aic_wifi_init(int mode, void *param);

/* WiFi 驱动反初始化: 释放全部驱动资源 (任务/VIF/socket)
 * 注意: platform 需先注销事件总线出口 aic_wifi_event_register(NULL) */
void aic_wifi_deinit(int mode);

/* 当前 WiFi 工作模式读/写 (WIFI_MODE_*: STA/AP/APSTA/P2P/APP2P) */
int aic_wifi_mode_get(void);
void aic_wifi_mode_set(int mode);

/* 频点(MHz)→信道号 / 信道号→频点(MHz) 换算 (band: 0=2.4G, 1=5G) */
int aic_wifi_phy_freq_to_channel(uint8_t band, uint16_t freq);
uint16_t aic_wifi_phy_channel_to_freq(uint8_t band, int channel);

/* 全信道扫描 (异步触发; 结果完成后经 aic_wifi_getscan 获取)
 * return: 0 触发成功, 负值失败 */
int aic_wifi_scan(void);

/* 定向扫描: 仅对指定 SSID 发定向 probe (隐藏 AP 查找)
 * return: 0 成功, -1 参数非法/链路失败 */
int aic_wifi_super_scan(uint8_t *ssid);

/* 获取最近一次扫描结果 (写入 ap_list; 结构含 64 项 AP 表, 建议静态分配) */
void aic_wifi_getscan(wifi_ap_list_t *ap_list);

/* 固定速率发送配置 (测试用; argc 需 >= 4)
 * argv[0]=mcs index 0-11, argv[1]=带宽 0-20M/1-40M,
 * argv[2]=GI 0-800ns/1-400ns, argv[3]=格式 0-bg/2-HT/4-VHT/5-HE_SU */
int aic_wifi_fixrate(int argc, int argv[]);

/* 读取芯片温度 (℃) 到 temp; 0 成功, 负值 FW 请求失败 */
int aic_wifi_get_temp(int32_t *temp);

/* D80X2 专属: 获取双天线 RSSI (ant0/ant1), 非 X2 芯片返回错误 */
int aic_wifi_get_two_ant_rssi(int8_t *ant0, int8_t *ant1);

/* 功控等级配置: v2 仅 DW / v3 仅 D80/D80N (运行时按 chipid 分发,
 * 其余型号忽略并返回 0) */
int aic_wifi_send_txpwr_lvl_req(aic_txpwr_lvl_conf_v2_t *txpwrlvl);
int aic_wifi_send_txpwr_lvl_v3_req(aic_txpwr_lvl_conf_v3_t *txpwrlvl);

/* vendor hwconfig 参数下发 (结构定义见上方):
 * EDCA TXOP / 信道接入(EDCA 参数/重传/RTS) / CCA 阈值 */
int aic_wifi_set_acs_txop_param(struct aic_mm_set_acs_txop_req *req);
int aic_wifi_set_channel_access_param(struct aic_mm_set_channel_access_req *req);
int aic_wifi_set_cca_threshold_param(struct aic_mm_set_cca_threshold_req *req);

/* AMPDU 聚合控制: en=1 禁用聚合, id=目标 sta_idx (下发 MM_SET_AGG_DISABLE_REQ) */
int aic_wifi_set_agg(unsigned char en,unsigned char id);

/* 配置扫描信道集 (2.4G 最多 14 个信道号) */
int aic_channel_set(aic_config_scan_chan *config_scan_chan);

/* 按监管域 (国家码+规则表) 更新信道配置并下发 FW (demo 表见 platform cmd) */
int aic_wifi_regdom_set(const aic_wifi_regdom_t *regdom);

/* 读取最近一次收/发数据帧的实际速率 (FW 上报瞬时值, 未连接为 0) */
uint32_t aic_wifi_rx_data_rate_get(void);
uint32_t aic_wifi_tx_data_rate_get(void);

/*
 * FW 日志 sev_filter 阈值常量 (FW 内部 LMAC DBG 约定, 与 Linux 驱动 debugfs
 * fw_dbg 节点 "DBG:XXX" token 表一致; 注意与 aic_log.h 的 host 打印级别无关)
 */
#define AIC_FW_SEV_NONE  0   /* 关闭 FW 日志 */
#define AIC_FW_SEV_CRT   1
#define AIC_FW_SEV_ERR   2
#define AIC_FW_SEV_WRN   3
#define AIC_FW_SEV_INF   4
#define AIC_FW_SEV_VRB   5

/*
 * FW 日志 mod_filter 模块位常量 (FW 内部 LMAC 模块, 与 Linux "MOD:XXX"
 * token 表一致; 注意与 aic_log.h 的 host 打印模块 AIC_MOD_* 无关)
 */
#define AIC_FW_MOD_ALL   0xFFFFFFFFu
#define AIC_FW_MOD_KE    (1u << 0)   /* Kernel 内核 */
#define AIC_FW_MOD_DBG   (1u << 1)   /* DBG 框架 */
#define AIC_FW_MOD_IPC   (1u << 2)   /* IPC 通信 */
#define AIC_FW_MOD_DMA   (1u << 3)   /* DMA */
#define AIC_FW_MOD_MM    (1u << 4)   /* MAC 管理 */
#define AIC_FW_MOD_TX    (1u << 5)   /* 发送路径 */
#define AIC_FW_MOD_RX    (1u << 6)   /* 接收路径 */
#define AIC_FW_MOD_PHY   (1u << 7)   /* PHY/射频 */

/* 开机默认打开的 FW 日志模块组合 (DBG/DMA/MM/TX/RX/PHY, 不含 KE/IPC) */
#define AIC_FW_MOD_DEFAULT  (AIC_FW_MOD_DBG | AIC_FW_MOD_DMA | AIC_FW_MOD_MM | \
                             AIC_FW_MOD_TX  | AIC_FW_MOD_RX  | AIC_FW_MOD_PHY)

/*
 * FW 日志过滤器配置 (对应 Linux 驱动 debugfs fw_dbg 节点, 下发 DBG_SET_xxx_FILTER_REQ)
 * 前置条件: 先调 aic_wifi_set_lp_level(0, 1) 打开 FW 日志总闸门
 *
 * mod_filter 模块位图 (对应 Linux "MOD:XXX" token):
 *   bit0=KE bit1=DBG bit2=IPC bit3=DMA bit4=MM bit5=TX bit6=RX bit7=PHY
 *   0xFFFFFFFF = ALL
 * sev_filter 严重级别阈值 (对应 Linux "DBG:XXX" token, 只打 >= 阈值的日志):
 *   取值见 AIC_FW_SEV_xxx 宏
 *
 * 日志接收: fhost_rx() 处理总线 Host-Type 0x13 (CFG_PRINT) 包, 串口输出 "[FW] xxx"
 */
int aic_wifi_fw_log_set_mod_filter(uint32_t mod_filter);
int aic_wifi_fw_log_set_sev_filter(uint32_t sev_filter);

/*
 * FW 日志回传通道总开关 (对齐 Linux priv_cmd "fwlog_switch <0|1>"):
 * enable=1 打开 FW 日志重定向到 host (总线 Host-Type 0x13 CFG_PRINT 通道);
 * 这是日志能否回传的前提, 过滤器 (mod/sev) 只控制已产生日志的取舍
 */
int aic_wifi_fwlog_switch(uint32_t enable);

/*
 * FW 日志一站式开启: 回传通道总开关 + lp_level 总闸门 + mod/sev 过滤器
 * mod_filter/sev_filter 传 0 表示跳过该项 (保持 FW 当前值)
 * 典型用法: aic_wifi_fw_log_enable(0xFFFFFFFF, AIC_FW_SEV_INF)  // 全模块 + >=INF
 */
int aic_wifi_fw_log_enable(uint32_t mod_filter, uint32_t sev_filter);

/*
 * 温度补偿 (对齐 Linux TEMP_COMP_SET_REQ / TEMP_COMP_GET_REQ):
 * enable=1 打开, tmr_period_ms 温度采样/补偿周期(ms)。
 * 驱动初始化已按 Linux 行为默认打开 (enable=1, 15s), 一般无需调用;
 * 8801/DC/DW 固件不支持该命令, 下发会返回失败。
 * aic_wifi_temp_comp_get 成功时通过 degree 返回 FW 当前温度档位。
 */
int aic_wifi_temp_comp_set(uint32_t enable, uint32_t tmr_period_ms);
int aic_wifi_temp_comp_get(int32_t *degree);

/* host 事件总线出口 (谁实现谁注册): platform 在 aic_wifi_init 成功后注册
 * 自己的事件出口实现、deinit 前注销; host 库不引用任何 platform 符号,
 * 未注册时事件零开销丢弃。aic_wifi_event_ind 为 host 内部统一发射器
 * (NULL 守卫封装), 调用点不得直接持有回调指针。 */
void aic_wifi_event_register(aic_wifi_event_cb cb);
void aic_wifi_event_ind(AIC_WIFI_EVENT enEvent, aic_wifi_event_data *enData);

#ifdef CONFIG_STATION
/* 限定断线重连的扫描轮数 (0 = 不限制) */
void aic_wifi_scan_limit_set(uint8_t limit);
uint8_t aic_wifi_scan_limit_get(void);

/* 定向连接指定 BSSID (6 字节; 清除定向连接请重置全 0 后再 start) */
void aci_wifi_set_sta_connect_bssid(uint8_t *addr);

/* 深睡参数: listen_interval=监听间隔(beacon 数), dont_wait_bcmc=1 不等待组播 */
void aic_wifi_set_deepsleep_param(unsigned int listen_interval, unsigned int dont_wait_bcmc);

/* FW 省电级别: lp_level 0=不省电(性能优先, FW 日志需 0), 值越大越省电;
 * disable_filter=1 关闭 FW beacon 过滤; 0 成功, 负值 FW 请求失败 */
int aic_wifi_set_lp_level(uint8_t lp_level, uint8_t disable_filter);

/* STA 两态结果回调: CONNECTED 在 FW 端口授权完成后上报,
 * DISCONNECTED 在 FW 断联处理完成后上报 (传 NULL 忽略注册) */
void aic_wifi_sta_status_cb_set(aic_wifi_status_get_func func);

/* wpa 九态过程回调: 状态值即 wpa_states 枚举 (DISCONNECTED=0...COMPLETED=8),
 * 见上方 aic_wifi_wpa_state_notify_func 注释 (传 NULL 忽略注册) */
void aic_wifi_wpa_state_notify_cb_set(aic_wifi_wpa_state_notify_func func);

/* STA 启动并连接指定 AP (阻塞至关联+握手完成或超时)
 *
 * ssid:       目标 SSID ('\0' 结尾, 最长 32 字节)
 * pw:         密码 ('\0' 结尾); 开放网络传 NULL/空串;
 *             WEP 密钥 5/13 字节 ASCII 或 10/26 字节 hex
 * timeout_ms: BIT0 为 WEP 标志 (置位强制 key_mgmt NONE),
 *             其余位为连接超时 ms, 0 = 默认 30000
 *
 * return: 0=成功
 *         -1=模式门控拒绝 (当前 mode 非 STA/APSTA) 或控制链路打开失败
 *         -2=STA VIF 类型切换失败
 *         -4=netif 查找失败
 *         -7=关联失败 (扫描不到 AP/认证失败/超时)
 *         -9=STA 已连接 (需先 aic_wifi_stop_sta)
 *         -12=SoftAP/P2P GO 运行中, 单射频不支持 MCC, 需先停对端 */
int aic_wifi_start_sta(uint8_t * ssid, uint8_t * pw, int timeout_ms);

/* STA 停止: 幂等清理 WPA/VIF/DHCP/netif 与共享任务资源
 * (含被动断联后的残留控制面); 已停止时同样返回 0 */
int aic_wifi_stop_sta(void);

/* STA 链路状态: 1=已连接, 0=未连接 */
int aic_wifi_get_sta_status(void);

/* 当前关联 AP 的 RSSI (dBm, 数据帧实测; 未连接为 0) */
int8_t aic_wifi_ap_rssi_get(void);

/* 已连接 AP 信息 (SSID/BSSID/频段/速率/加密套件等); 未连接返回 NULL */
struct aic_connected_ap_info_t *aic_wifi_get_sta_connected_ap_info(void);
#endif

#ifdef CONFIG_SOFTAP
/* 启动 SoftAP (阻塞至 beacon 就绪)
 * 仅 AP/APSTA/APP2P 模式允许; return: >=0 成功 (net_id), -1 模式拒绝/启动失败
 * APSTA 并发时 SoftAP 自动跟随 STA 信道 */
int aic_wifi_start_ap(struct aic_ap_cfg *cfg);

/* 停止 SoftAP: 幂等 (已停止同样返回 0); APSTA/APP2P 并发时保留对端模式 */
int aic_wifi_stop_ap(void);

/* SoftAP 状态 (AIC_WIFI_AP_xxx: IDLE/STARTED/FAILED 等) */
int aic_wifi_get_ap_status(void);

/* SoftAP 所在 fhost vif 索引 (单 AP=0, APSTA/APP2P 并发=2); 无 AP 返回 -1 */
int aic_wifi_get_ap_vif_idx(void);

/* SoftAP 省电级别 (AP_PS_CLK_1~5, 值越大越省电); 非法值返回 -1 */
int aic_wifi_set_ps_lvl(int lvl);

/* 黑/白名单管理 (fhost_vif_idx 用 aic_wifi_get_ap_vif_idx 获取):
 * add=加入 mac, clear=清空, get=导出列表 (mac 数组, list_len 输出字节数) */
int aic_wifi_clear_blacklist(int fhost_vif_idx);
int aic_wifi_clear_whitelist(int fhost_vif_idx);
int aic_wifi_add_blacklist(int fhost_vif_idx, struct macaddr *macaddr);
int aic_wifi_add_whitelist(int fhost_vif_idx, struct macaddr *macaddr);
int aic_wifi_get_blacklist(int fhost_vif_idx, uint8_t *list, int *list_len);
int aic_wifi_get_whitelist(int fhost_vif_idx, uint8_t *list, int *list_len);

/* MAC ACL 模式: 0=关闭, 1=黑名单, 2=白名单 */
int aic_ap_macaddr_acl(int fhost_vif_idx, uint8_t acl);

/* 关联 STA 列表格式化为字符串 "[i]=xx:xx:xx id:n" (逐条覆盖写入 str) */
void aic_wifi_get_stalist2str(char* str);

/* 关联 STA 数量 / 链表 / 指定 RSSI (addr=6 字节 mac; 无 AP 时 0/NULL) */
uint8_t aic_ap_get_associated_sta_cnt(void);
void *aic_ap_get_associated_sta_list(void);
int8_t aic_ap_get_associated_sta_rssi(uint8_t *addr);

/* SoftAP 当前工作信道号 (ACS 选定后生效值) */
int8_t aic_ap_get_acs_start_channel(void);

/* WPS 注册流程: pbc/pin/disable/cacel(拼写沿用历史接口)/config_methods */
int aic_ap_wps_pbc(int fhost_vif_idx);
int aic_ap_wps_pin(int fhost_vif_idx,char *pin);
int aic_ap_wps_disable(int fhost_vif_idx);
int aic_ap_wps_cacel(int fhost_vif_idx);
int aic_ap_wps_config_methods(char *methods);

/* AP 内 STA 隔离 (1=开启: 关联 STA 间互访禁止) */
int aic_ap_isolate_get(void);
void aic_ap_isolate_set(int value);
#endif

#ifdef CONFIG_P2P_SUPPORT
/* 启动 P2P GO (阻塞至 GROUP_ADD 完成; 需先经 wifi_switch_mode 置 P2P/APP2P)
 * cfg: SSID/密码/频段/信道/ACS 等; return: 0 成功, -1 模式拒绝/启动失败
 * APP2P 并发时 GO 自动跟随 SoftAP 信道 */
int aic_wifi_start_p2p(struct aic_p2p_cfg *cfg);

/* 停止 P2P: 幂等 (未启动同样返回 0); APP2P 并发时保留 SoftAP 模式 */
int aic_wifi_stop_p2p(void);

/* P2P 状态 (AIC_WIFI_P2P_xxx) */
int aic_wifi_get_p2p_status(void);
#endif

#endif /* _WIFI_API_H_ */
