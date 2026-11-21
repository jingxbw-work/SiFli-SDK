/*
 * SPDX-FileCopyrightText: 2019-2026 SiFli Technologies(Nanjing) Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#ifndef LV_EXECUTION_CONTEXT_PRIVATE_H
#define LV_EXECUTION_CONTEXT_PRIVATE_H
#include "lv_execution_context.h"
#if LV_USE_EXECUTION_CONTEXT
void lv_event_cancel_context(lv_execution_context_t owner);
void lv_timer_cancel_context(lv_execution_context_t owner);
void lv_anim_cancel_context(lv_execution_context_t owner);
void lv_anim_timeline_cancel_context(lv_execution_context_t owner);
void lv_anim_timeline_context_deinit(void);
void lv_obj_cancel_context(lv_execution_context_t owner);
void lv_group_cancel_context(lv_execution_context_t owner);
#endif
#endif
