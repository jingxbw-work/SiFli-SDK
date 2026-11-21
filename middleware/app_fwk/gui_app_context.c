/*
 * SPDX-FileCopyrightText: 2019-2026 SiFli Technologies(Nanjing) Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include <rtthread.h>
#include "gui_app_context.h"

RT_WEAK uint32_t gui_app_context_enter(const char *app_id, const void *page)
{
    (void)app_id;
    (void)page;
    return 0;
}

RT_WEAK void gui_app_context_leave(uint32_t previous)
{
    (void)previous;
}

RT_WEAK void gui_app_context_start_failed(const char *app_id, int error)
{
    (void)app_id;
    (void)error;
}

RT_WEAK void gui_app_context_page_destroyed(const char *app_id, const void *page)
{
    (void)app_id;
    (void)page;
}

RT_WEAK void gui_app_context_page_active(const char *app_id, const void *page, bool active)
{
    (void)app_id;
    (void)page;
    (void)active;
}
