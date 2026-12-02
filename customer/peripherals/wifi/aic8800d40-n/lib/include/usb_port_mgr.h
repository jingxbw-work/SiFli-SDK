/*
 * Copyright (C) 2018-2025 AICSemi Ltd.
 *
 * All Rights Reserved
 *
 * AIC8800 USB connection manager - shared, platform-independent framework.
 */

#ifndef _USB_PORT_MGR_H_
#define _USB_PORT_MGR_H_

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Posted from a task or deferred ISR context that can take a short mutex. */
enum usb_mgr_event {
    USB_MGR_EVT_MOUNT_SUCC = 0,
    USB_MGR_EVT_UNMOUNT,
    USB_MGR_EVT_BRINGUP_REQ,
};

enum usb_mgr_state {
    USB_MGR_ST_DETACHED = 0,
    USB_MGR_ST_BRINGING_UP,
    USB_MGR_ST_READY,
    USB_MGR_ST_LINK_DOWN,
};

struct usb_mgr_ops {
    /* Establish the data plane on an already-claimed device. Runs in the
     * manager task and may block. RX is armed separately on reconnect. */
    int  (*bringup)(void);
    /* Must be idempotent. Called only in the manager task context. */
    void (*rx_arm)(void);
    void (*rx_disarm)(void);
    /* Optional periodic LINK_DOWN work (root-hub polling, port scan, etc.). */
    void (*recover)(void);
    /* Optional last-resort recovery after link_down_timeout_ms. */
    int  (*manual_remount)(void);
    uint32_t link_down_timeout_ms;
    uint32_t early_remount_ms;
    /* Delay after reconnect before the host may issue commands again. */
    uint32_t reconnect_settle_ms;
};

/* task_stack/task_prio follow aicwf_rtos_task_create() conventions. */
int  usb_mgr_init(const struct usb_mgr_ops *ops, int task_stack, int task_prio);
bool usb_mgr_is_inited(void);
void usb_mgr_post_event(enum usb_mgr_event evt);
int  usb_mgr_bringup_sync(uint32_t timeout_ms);
int  usb_mgr_wait_reconnect(uint32_t timeout_ms);
bool usb_mgr_is_ready(void);
const char *usb_mgr_state_name(void);

#ifdef __cplusplus
}
#endif

#endif /* _USB_PORT_MGR_H_ */
