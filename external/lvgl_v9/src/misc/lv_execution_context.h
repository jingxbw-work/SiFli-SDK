/*
 * SPDX-FileCopyrightText: 2019-2026 SiFli Technologies(Nanjing) Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file lv_execution_context.h
 * Optional ownership of objects and deferred callbacks.
 */

#ifndef LV_EXECUTION_CONTEXT_H
#define LV_EXECUTION_CONTEXT_H

#include "../lv_conf_internal.h"
#include <stdint.h>
#include <stdbool.h>

#ifndef LV_USE_EXECUTION_CONTEXT
#define LV_USE_EXECUTION_CONTEXT 0
#endif

#ifdef __cplusplus
extern "C" {
#endif

#if LV_USE_EXECUTION_CONTEXT

typedef uint32_t lv_execution_context_t;
#define LV_EXECUTION_CONTEXT_INVALID UINT32_MAX

/* Platform hooks. Zero is the system context: retain(0) succeeds and
 * release(0) does nothing. Capture returns a borrowed token. Retain must
 * accept a live, already referenced owner during teardown as well.
 * Enter pins the exact previous execution token before switching; leave
 * restores it before dropping that pin. Capture may return a logical owner
 * different from that token (for example, the parent of a memory credit).
 * Enter returns that pinned previous token, or INVALID without switching or
 * retaining on failure. Hooks must not dispatch callbacks.
 * Enable this option consistently in LVGL and every module using LVGL.
 */
lv_execution_context_t lv_execution_context_capture(void);
/* Closed owners reject new registrations and ordinary dispatch. Cleanup may
 * still enter a closed owner while its references remain alive. */
bool lv_execution_context_is_open(lv_execution_context_t token);
/* True for root itself and its descendants. Both tokens remain referenced
 * during this query. The platform supplies the ownership hierarchy. */
bool lv_execution_context_matches(lv_execution_context_t token, lv_execution_context_t root);
bool lv_execution_context_retain(lv_execution_context_t token);
void lv_execution_context_release(lv_execution_context_t token);
lv_execution_context_t lv_execution_context_enter(lv_execution_context_t token);
void lv_execution_context_leave(lv_execution_context_t previous);

/* Call on the LVGL thread, outside callbacks, after closing the owner and
 * draining in-flight work. Unregisters deferred work and deletes owned objects
 * for this owner and descendants selected by matches().
 * Application cleanup runs before this function; module unload runs afterwards. */
void lv_execution_context_cancel(lv_execution_context_t owner);

typedef struct {
    lv_execution_context_t owner;
    lv_execution_context_t previous;
    bool active;
} lv_execution_context_guard_t;

bool lv_execution_context_acquire(lv_execution_context_t * owner);
bool lv_execution_context_guard_enter(lv_execution_context_guard_t * guard, lv_execution_context_t owner);
bool lv_execution_context_callback_enter(lv_execution_context_guard_t * guard, lv_execution_context_t owner);
void lv_execution_context_guard_leave(lv_execution_context_guard_t * guard);

#endif /* LV_USE_EXECUTION_CONTEXT */

#ifdef __cplusplus
} /* extern "C" */
#endif
#endif /* LV_EXECUTION_CONTEXT_H */
