/*
 * SPDX-FileCopyrightText: 2019-2026 SiFli Technologies(Nanjing) Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "lv_execution_context_private.h"

#if LV_USE_EXECUTION_CONTEXT
bool lv_execution_context_acquire(lv_execution_context_t * owner)
{
    *owner = lv_execution_context_capture();
    return lv_execution_context_is_open(*owner) && lv_execution_context_retain(*owner);
}

bool lv_execution_context_guard_enter(lv_execution_context_guard_t * guard, lv_execution_context_t owner)
{
    guard->active = false;
    if(!lv_execution_context_retain(owner)) return false;
    guard->owner = owner;
    guard->previous = lv_execution_context_enter(owner);
    if(guard->previous == LV_EXECUTION_CONTEXT_INVALID) {
        lv_execution_context_release(owner);
        return false;
    }
    guard->active = true;
    return true;
}

bool lv_execution_context_callback_enter(lv_execution_context_guard_t * guard, lv_execution_context_t owner)
{
    guard->active = false;
    return lv_execution_context_is_open(owner) && lv_execution_context_guard_enter(guard, owner);
}

void lv_execution_context_guard_leave(lv_execution_context_guard_t * guard)
{
    if(!guard->active) return;
    lv_execution_context_leave(guard->previous);
    guard->active = false;
    lv_execution_context_release(guard->owner);
}

void lv_execution_context_cancel(lv_execution_context_t owner)
{
    if(owner == 0 || owner == LV_EXECUTION_CONTEXT_INVALID || lv_execution_context_is_open(owner)) return;
    lv_execution_context_guard_t guard;
    if(!lv_execution_context_guard_enter(&guard, owner)) return;
    /*Widget destructors may still own timers and animation handles.*/
    lv_obj_cancel_context(owner);
    lv_anim_cancel_context(owner);
    lv_anim_timeline_cancel_context(owner);
    lv_timer_cancel_context(owner);
    lv_event_cancel_context(owner);
    lv_group_cancel_context(owner);
    lv_execution_context_guard_leave(&guard);
}
#endif
