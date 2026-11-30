/*
 * SPDX-FileCopyrightText: 2019-2022 SiFli Technologies(Nanjing) Co., Ltd
 *
 * SPDX-License-Identifier: Apache-2.0
 */


/*********************
 *      INCLUDES
 *********************/

#include "lv_draw_epic.h"

#if LV_USE_DRAW_EPIC
#include "lv_epic_utils.h"

#include "../../misc/lv_area_private.h"
#include "lv_draw_sw_mask_private.h"
#include "../lv_draw_private.h"
#include "lv_draw_sw.h"


#include "blend/lv_draw_sw_blend_private.h"
#include "lv_draw_sw_grad.h"

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *  STATIC VARIABLES
 **********************/

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

void lv_draw_epic_fill(lv_draw_task_t *draw_task, const lv_draw_fill_dsc_t *dsc,
                       const lv_area_t *coords)
{
    if (dsc->opa <= (lv_opa_t)LV_OPA_MIN)
        return;

    lv_layer_t *layer = draw_task->target_layer;

    lv_area_t blend_area;
    if (!lv_area_intersect(&blend_area, coords, &draw_task->clip_area))
        return;

    if (!lv_area_intersect(&blend_area, &blend_area, &layer->buf_area))
        return;

    lv_grad_dir_t grad_dir = (lv_grad_dir_t) dsc->grad.dir;

    drv_epic_render_buf *render_buf = render_list_get_current_buf();
    if (render_buf == NULL) {
        LV_LOG_ERROR("EPIC: No render buffer available for fill operation\n");
        return;
    }

    int32_t coord_offset_x = 0;
    int32_t coord_offset_y = 0;
    bool is_sub_layer = false;
    lv_epic_get_coord_offset(draw_task, &coord_offset_x, &coord_offset_y, &is_sub_layer);

    lv_area_t op_blend_area;
    lv_epic_area_to_render_coords(&blend_area, coord_offset_x, coord_offset_y, &op_blend_area);

    if (!lv_epic_clip_area_by_render_buf(&op_blend_area, render_buf))
    {
        return;
    }

    if (LV_GRAD_DIR_NONE == grad_dir)
    {
        drv_epic_operation *op = drv_epic_alloc_op(render_buf);
        if (op == NULL)
        {
            LV_LOG("EPIC: Failed to allocate fill operation\n");
            return;
        }

        op->clip_area.x0 = op_blend_area.x1;
        op->clip_area.y0 = op_blend_area.y1;
        op->clip_area.x1 = op_blend_area.x2;
        op->clip_area.y1 = op_blend_area.y2;

        if (dsc->radius != 0 || dsc->opa < LV_OPA_MAX)
        {
            lv_area_t rect_area_local;
            uint32_t alpha = dsc->opa;

            lv_epic_area_to_render_coords(coords, coord_offset_x, coord_offset_y, &rect_area_local);

            op->op = DRV_EPIC_DRAW_RECT;
            op->desc.rectangle.area.x0 = rect_area_local.x1;
            op->desc.rectangle.area.y0 = rect_area_local.y1;
            op->desc.rectangle.area.x1 = rect_area_local.x2;
            op->desc.rectangle.area.y1 = rect_area_local.y2;
            op->desc.rectangle.radius = dsc->radius;
            op->desc.rectangle.top_fillet = (dsc->radius != 0) ? 1 : 0;
            op->desc.rectangle.bot_fillet = (dsc->radius != 0) ? 1 : 0;
            op->desc.rectangle.argb8888 = (alpha << 24) | (dsc->color.red << 16)
                                         | (dsc->color.green << 8) | dsc->color.blue;
        }
        else
        {
            op->op = DRV_EPIC_DRAW_FILL;
            op->desc.fill.r = dsc->color.red;
            op->desc.fill.g = dsc->color.green;
            op->desc.fill.b = dsc->color.blue;
            op->desc.fill.opa = dsc->opa;
        }

        drv_epic_commit_op(op);
    }
    else
    {
        LV_LOG_ERROR("EPIC: Gradient fill is not supported in render-list mode\n");
        return;
    }
}

void lv_draw_epic_box_shadow(lv_draw_task_t *draw_task, const lv_draw_box_shadow_dsc_t *dsc,
                             const lv_area_t *coords)
{
    if (dsc->opa <= (lv_opa_t)LV_OPA_MIN || dsc->width <= 0)
        return;

    drv_epic_render_buf *render_buf = render_list_get_current_buf();
    if (render_buf == NULL)
        return;

    int32_t coord_offset_x = 0;
    int32_t coord_offset_y = 0;
    bool is_sub_layer = false;
    lv_epic_get_coord_offset(draw_task, &coord_offset_x, &coord_offset_y, &is_sub_layer);

    int32_t half = dsc->width / 2 + 1;
    lv_area_t outer = *coords;
    lv_area_move(&outer, dsc->ofs_x, dsc->ofs_y);
    outer.x1 -= (dsc->spread + half);
    outer.y1 -= (dsc->spread + half);
    outer.x2 += (dsc->spread + half);
    outer.y2 += (dsc->spread + half);

    lv_area_t clip_abs;
    if (!lv_area_intersect(&clip_abs, &outer, &draw_task->clip_area))
        return;

    lv_area_t clip_local;
    lv_area_t area_local;
    lv_epic_area_to_render_coords(&clip_abs, coord_offset_x, coord_offset_y, &clip_local);
    lv_epic_area_to_render_coords(coords, coord_offset_x, coord_offset_y, &area_local);
    if (!lv_epic_clip_area_by_render_buf(&clip_local, render_buf))
        return;

    int32_t coords_w = lv_area_get_width(coords);
    int32_t coords_h = lv_area_get_height(coords);
    int32_t rout = dsc->radius;
    int32_t short_side = LV_MIN(coords_w, coords_h);
    if (rout > (short_side >> 1)) rout = short_side >> 1;
    if (rout < 0) rout = 0;

    drv_epic_operation *op = drv_epic_alloc_op(render_buf);
    if (op == NULL)
        return;

    op->op = DRV_EPIC_DRAW_SHADOW;
    op->clip_area.x0 = (int16_t)clip_local.x1;
    op->clip_area.y0 = (int16_t)clip_local.y1;
    op->clip_area.x1 = (int16_t)clip_local.x2;
    op->clip_area.y1 = (int16_t)clip_local.y2;

    op->desc.shadow.area.x0 = (int16_t)area_local.x1;
    op->desc.shadow.area.y0 = (int16_t)area_local.y1;
    op->desc.shadow.area.x1 = (int16_t)area_local.x2;
    op->desc.shadow.area.y1 = (int16_t)area_local.y2;
    op->desc.shadow.radius = (uint16_t)rout;
    op->desc.shadow.width = (uint16_t)dsc->width;
    op->desc.shadow.spread = (int16_t)dsc->spread;
    op->desc.shadow.ofs_x = (int16_t)dsc->ofs_x;
    op->desc.shadow.ofs_y = (int16_t)dsc->ofs_y;
    op->desc.shadow.mask_owned = 0;
    op->desc.shadow.argb8888 = ((uint32_t)dsc->opa << 24) |
                               ((uint32_t)dsc->color.red << 16) |
                               ((uint32_t)dsc->color.green << 8) |
                               (uint32_t)dsc->color.blue;

    drv_epic_commit_op(op);
}

/**********************
 *   STATIC FUNCTIONS
 **********************/


#endif /*LV_USE_DRAW_EPIC*/
