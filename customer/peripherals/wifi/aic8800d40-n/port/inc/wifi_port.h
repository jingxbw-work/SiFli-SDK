/*
 * Copyright (C) 2018-2024 AICSemi Ltd.
 *
 * All Rights Reserved
 *
 * WiFi shared type definitions (no ops dispatch).
 */

#ifndef _WIFI_PORT_H_
#define _WIFI_PORT_H_

#include "wifi_def.h"
#include "aic_porting_types.h"
#include "rtos_port.h"

struct aic_wifi_dev
{
    rtos_semaphore   wifi_task_sem;
    rtos_task_handle wifi_task_init_hdl;

    uint32_t         wifi_drive_op;
    uint32_t         wifi_config_st;
    uint32_t         wifi_init_status;
    AIC_WIFI_MODE    wifi_mode;
    AIC_WIFI_AP_MODE wifi_ap_mode;
    int              g_wifi_init;
};

extern struct aic_wifi_dev aicwf_wifi_dev;

/* ---- WiFi 事件总线 / 模式同步公开接口 (platform/wifi/wifi_port.c 实现) ---- */
/* host→platform 事件回调出口: 驱动初始化时经 host 公开 API
 * aic_wifi_event_register() 注册进 host 库, host 内部异步事件经此进入
 * platform, 再转发到 aic_wifi_ext_event_register 注册的扩展回调。 */
void aic_wifi_event_callback(AIC_WIFI_EVENT enEvent, aic_wifi_event_data *enData);
/* 注册通用事件扩展回调 (rt_wlan / zephyr 等桥接层消费全量事件)。 */
void aic_wifi_ext_event_register(aic_wifi_event_cb cb);
/* 同步 platform/driver 两级模式, STA + AP 时切换为 APSTA。 */
int wifi_switch_mode(AIC_WIFI_MODE mode);
void wifi_set_mode(AIC_WIFI_MODE mode);

#endif /* _WIFI_PORT_H_ */
