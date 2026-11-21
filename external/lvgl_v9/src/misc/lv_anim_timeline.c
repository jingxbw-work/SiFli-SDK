/**
 * @file lv_anim_timeline.c
 *
 */

/*********************
 *      INCLUDES
 *********************/
#include "lv_anim_private.h"
#include "lv_assert.h"
#include "lv_anim_timeline_private.h"
#include "lv_execution_context_private.h"
#include "../stdlib/lv_mem.h"
#include "../stdlib/lv_string.h"
#if LV_USE_OBJ_NAME
    #include "../core/lv_obj_tree.h"
#endif

/*********************
 *      DEFINES
 *********************/

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/
static void anim_timeline_exec_cb(void * var, int32_t v);
static void anim_timeline_set_act_time(lv_anim_timeline_t * at, uint32_t act_time);
static int32_t anim_timeline_path_cb(const lv_anim_t * a);
#if LV_USE_EXECUTION_CONTEXT
static void exec_anim_owned(lv_anim_timeline_t * at, lv_anim_t * a, int32_t v);
static void timeline_free(lv_anim_timeline_t * at);
static bool timeline_entry_is_open(lv_anim_timeline_t * at, const lv_anim_t * a);
#else
static void exec_anim(lv_anim_t * a, int32_t v);
#endif

/**********************
 *  STATIC VARIABLES
 **********************/
#if LV_USE_EXECUTION_CONTEXT
static lv_anim_timeline_t * context_timelines;
#endif

/**********************
 *      MACROS
 **********************/

/**********************
 *   GLOBAL FUNCTIONS
 **********************/

lv_anim_timeline_t * lv_anim_timeline_create(void)
{
    lv_anim_timeline_t * at = lv_malloc_zeroed(sizeof(lv_anim_timeline_t));
    LV_ASSERT_MALLOC(at);
#if LV_USE_EXECUTION_CONTEXT
    if(at && !lv_execution_context_acquire(&at->execution_context)) {
        lv_free(at);
        return NULL;
    }
    if(at) {
        at->context_next = context_timelines;
        context_timelines = at;
    }
#endif
    return at;
}

void lv_anim_timeline_delete(lv_anim_timeline_t * at)
{
    LV_ASSERT_NULL(at);

#if LV_USE_EXECUTION_CONTEXT
    if(at->pending_delete) return;
    at->pending_delete = true;
    lv_anim_timeline_pause(at);
    if(at->execution_depth == 0) timeline_free(at);
#else
    lv_anim_timeline_pause(at);

    lv_free(at->anim_dsc);
    lv_free(at);
#endif
}

void lv_anim_timeline_add(lv_anim_timeline_t * at, uint32_t start_time, const lv_anim_t * a)
{
    LV_ASSERT_NULL(at);

#if LV_USE_EXECUTION_CONTEXT
    if(at->pending_delete) return;
    lv_anim_timeline_dsc_t entry;
    lv_memzero(&entry, sizeof(entry));
    entry.anim = *a;
    if(!lv_execution_context_acquire(&entry.anim.execution_context)) return;
    entry.start_time = start_time;
    lv_anim_timeline_dsc_t * entries = lv_realloc(at->anim_dsc,
        (at->anim_dsc_cnt + 1) * sizeof(lv_anim_timeline_dsc_t));
    if(!entries) {
        lv_execution_context_release(entry.anim.execution_context);
        return;
    }
    at->anim_dsc = entries;
    at->anim_dsc[at->anim_dsc_cnt++] = entry;
#else
    at->anim_dsc_cnt++;
    at->anim_dsc = lv_realloc(at->anim_dsc, at->anim_dsc_cnt * sizeof(lv_anim_timeline_dsc_t));

    LV_ASSERT_MALLOC(at->anim_dsc);

    at->anim_dsc[at->anim_dsc_cnt - 1].anim = *a;
    at->anim_dsc[at->anim_dsc_cnt - 1].start_time = start_time;
#endif
}

uint32_t lv_anim_timeline_start(lv_anim_timeline_t * at)
{
    LV_ASSERT_NULL(at);

    uint32_t playtime = lv_anim_timeline_get_playtime(at);
    uint32_t repeat = at->repeat_count;
    uint32_t repeat_delay = at->repeat_delay;
    uint32_t start = at->act_time;
    uint32_t end = at->reverse ? 0 : playtime;
    uint32_t duration = end > start ? end - start : start - end;

    if((!at->reverse && at->act_time == 0) || (at->reverse && at->act_time == playtime)) {
        for(uint32_t i = 0; i < at->anim_dsc_cnt; i++) {
            at->anim_dsc[i].is_started   = 0;
            at->anim_dsc[i].is_completed = 0;
        }
    }

    /*Apply the delay only if playing from any ends*/
    uint32_t delay = 0;
    if(!at->reverse && at->act_time == 0) delay = at->delay;
    else if(at->reverse && at->act_time == playtime) delay = at->delay;

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, at);
    lv_anim_set_exec_cb(&a, anim_timeline_exec_cb);
    lv_anim_set_values(&a, start, end);
    lv_anim_set_duration(&a, duration);
    lv_anim_set_delay(&a, delay);
    lv_anim_set_path_cb(&a, anim_timeline_path_cb);
    lv_anim_set_repeat_count(&a, repeat);
    lv_anim_set_repeat_delay(&a, repeat_delay);
#if LV_USE_EXECUTION_CONTEXT
    lv_execution_context_guard_t guard;
    if(!lv_execution_context_guard_enter(&guard, at->execution_context)) return 0;
#endif
    lv_anim_start(&a);
#if LV_USE_EXECUTION_CONTEXT
    lv_execution_context_guard_leave(&guard);
#endif
    return playtime;
}

void lv_anim_timeline_pause(lv_anim_timeline_t * at)
{
    LV_ASSERT_NULL(at);

    lv_anim_delete(at, anim_timeline_exec_cb);
}

void lv_anim_timeline_set_reverse(lv_anim_timeline_t * at, bool reverse)
{
    LV_ASSERT_NULL(at);
    at->reverse = reverse;
}

void lv_anim_timeline_set_delay(lv_anim_timeline_t * at, uint32_t delay)
{
    LV_ASSERT_NULL(at);
    at->delay = delay;
}

void lv_anim_timeline_set_repeat_count(lv_anim_timeline_t * at, uint32_t cnt)
{
    LV_ASSERT_NULL(at);
    at->repeat_count = cnt;
}

void lv_anim_timeline_set_repeat_delay(lv_anim_timeline_t * at, uint32_t delay)
{
    LV_ASSERT_NULL(at);
    at->repeat_delay = delay;
}

void lv_anim_timeline_set_progress(lv_anim_timeline_t * at, uint16_t progress)
{
    LV_ASSERT_NULL(at);

    uint32_t playtime = lv_anim_timeline_get_playtime(at);
    uint32_t act_time = lv_map(progress, 0, LV_ANIM_TIMELINE_PROGRESS_MAX, 0, playtime);
    anim_timeline_set_act_time(at, act_time);
}

void lv_anim_timeline_set_user_data(lv_anim_timeline_t * at, void * user_data)
{
    LV_ASSERT_NULL(at);
    at->user_data = user_data;
}

uint32_t lv_anim_timeline_get_playtime(lv_anim_timeline_t * at)
{
    LV_ASSERT_NULL(at);

    uint32_t playtime = 0;
    for(uint32_t i = 0; i < at->anim_dsc_cnt; i++) {
        uint32_t end = lv_anim_get_playtime(&at->anim_dsc[i].anim);
        if(end == LV_ANIM_PLAYTIME_INFINITE)
            return end;
        end += at->anim_dsc[i].start_time;
        if(end > playtime) {
            playtime = end;
        }
    }

    return playtime;
}

bool lv_anim_timeline_get_reverse(lv_anim_timeline_t * at)
{
    LV_ASSERT_NULL(at);
    return at->reverse;
}


uint32_t lv_anim_timeline_get_delay(lv_anim_timeline_t * at)
{
    LV_ASSERT_NULL(at);
    return at->delay;
}

uint16_t lv_anim_timeline_get_progress(lv_anim_timeline_t * at)
{
    LV_ASSERT_NULL(at);
    uint32_t playtime = lv_anim_timeline_get_playtime(at);
    return lv_map(at->act_time, 0, playtime, 0, LV_ANIM_TIMELINE_PROGRESS_MAX);
}

uint32_t lv_anim_timeline_get_repeat_count(lv_anim_timeline_t * at)
{
    LV_ASSERT_NULL(at);
    return  at->repeat_count;
}

uint32_t lv_anim_timeline_get_repeat_delay(lv_anim_timeline_t * at)
{
    LV_ASSERT_NULL(at);
    return  at->repeat_delay;
}

void * lv_anim_timeline_get_user_data(lv_anim_timeline_t * at)
{
    LV_ASSERT_NULL(at);
    return at->user_data;
}

void lv_anim_timeline_merge(lv_anim_timeline_t * dest, const lv_anim_timeline_t * src, int32_t delay)
{
    uint32_t i;
#if LV_USE_EXECUTION_CONTEXT
    const uint32_t count = src->anim_dsc_cnt;
#endif
    for(i = 0; i <
#if LV_USE_EXECUTION_CONTEXT
        count
#else
        src->anim_dsc_cnt
#endif
        ; i++) {
        uint32_t anim_delay = src->anim_dsc[i].start_time + delay;
#if LV_USE_EXECUTION_CONTEXT
        lv_execution_context_guard_t guard;
        if(!lv_execution_context_guard_enter(&guard, src->anim_dsc[i].anim.execution_context)) continue;
#endif
        lv_anim_timeline_add(dest, anim_delay, &src->anim_dsc[i].anim);
#if LV_USE_EXECUTION_CONTEXT
        lv_execution_context_guard_leave(&guard);
#endif
    }
}


/**********************
 *   STATIC FUNCTIONS
 **********************/

static void anim_timeline_set_act_time(lv_anim_timeline_t * at, uint32_t act_time)
{
#if LV_USE_EXECUTION_CONTEXT
    if(at->pending_delete || at->execution_depth) return;
    if(!lv_execution_context_is_open(at->execution_context)) return;
    at->execution_depth++;
    const uint32_t count = at->anim_dsc_cnt;
#endif
    at->act_time = act_time;
    bool anim_timeline_is_started = (lv_anim_get(at, anim_timeline_exec_cb) != NULL);
    for(uint32_t i = 0; i <
#if LV_USE_EXECUTION_CONTEXT
        count
#else
        at->anim_dsc_cnt
#endif
        ; i++) {
#if LV_USE_EXECUTION_CONTEXT
        /*A callback may append entries or delete the timeline. Keep this entry stable.*/
        lv_anim_timeline_dsc_t entry = at->anim_dsc[i];
        lv_anim_timeline_dsc_t * anim_dsc = &entry;
        lv_execution_context_guard_t guard;
        if(!lv_execution_context_callback_enter(&guard, entry.anim.execution_context)) continue;
#else
        lv_anim_timeline_dsc_t * anim_dsc = &(at->anim_dsc[i]);
#endif
        lv_anim_t * a = &(anim_dsc->anim);

        uint32_t start_time = anim_dsc->start_time;
        int32_t value = 0;

        if(act_time < start_time && a->early_apply) {
            if(anim_timeline_is_started) {
                if(at->reverse) {
                    if(!anim_dsc->is_started && a->start_cb)  a->start_cb(a);
                    anim_dsc->is_started = 1;
                }
                else {
                    anim_dsc->is_started = 0;
                }
            }

            value = a->start_value;
#if LV_USE_EXECUTION_CONTEXT
            if(!timeline_entry_is_open(at, a)) goto entry_done;
            exec_anim_owned(at, a, value);
            if(!timeline_entry_is_open(at, a)) goto entry_done;
#else
            exec_anim(a, value);
#endif

            if(anim_timeline_is_started) {
                if(at->reverse) {
                    if(!anim_dsc->is_completed && a->completed_cb) a->completed_cb(a);
                    anim_dsc->is_completed = 1;
                }
                else {
                    anim_dsc->is_completed = 0;
                }
            }
        }
        else if(act_time >= start_time && act_time <= (start_time + a->duration)) {
            if(anim_timeline_is_started) {
                if(!anim_dsc->is_started && a->start_cb) a->start_cb(a);
                anim_dsc->is_started = 1;
            }

            a->act_time = act_time - start_time;
#if LV_USE_EXECUTION_CONTEXT
            if(!timeline_entry_is_open(at, a)) goto entry_done;
#endif
            value = a->path_cb(a);
#if LV_USE_EXECUTION_CONTEXT
            if(!timeline_entry_is_open(at, a)) goto entry_done;
            exec_anim_owned(at, a, value);
            if(!timeline_entry_is_open(at, a)) goto entry_done;
#else
            exec_anim(a, value);
#endif

            if(anim_timeline_is_started) {
                if(at->reverse) {
                    if(act_time == start_time) {
                        if(!anim_dsc->is_completed && a->completed_cb) a->completed_cb(a);
                        anim_dsc->is_completed = 1;
                    }
                    else {
                        anim_dsc->is_completed = 0;
                    }
                }
                else {
                    if(act_time == (start_time + a->duration)) {
                        if(!anim_dsc->is_completed && a->completed_cb) a->completed_cb(a);
                        anim_dsc->is_completed = 1;
                    }
                    else {
                        anim_dsc->is_completed = 0;
                    }
                }
            }
        }
        else if(act_time > start_time + a->duration) {
            if(anim_timeline_is_started) {
                if(at->reverse) {
                    anim_dsc->is_started = 0;
                }
                else {
                    if(!anim_dsc->is_started && a->start_cb) a->start_cb(a);
                    anim_dsc->is_started = 1;
                }
            }

            value = a->end_value;
#if LV_USE_EXECUTION_CONTEXT
            if(!timeline_entry_is_open(at, a)) goto entry_done;
            exec_anim_owned(at, a, value);
            if(!timeline_entry_is_open(at, a)) goto entry_done;
#else
            exec_anim(a, value);
#endif

            if(anim_timeline_is_started) {
                if(at->reverse) {
                    anim_dsc->is_completed = 0;
                }
                else {
                    if(!anim_dsc->is_completed && a->completed_cb) a->completed_cb(a);
                    anim_dsc->is_completed = 1;
                }
            }
        }
#if LV_USE_EXECUTION_CONTEXT
entry_done:
        if(!at->pending_delete) at->anim_dsc[i] = entry;
        lv_execution_context_guard_leave(&guard);
        if(at->pending_delete || !lv_execution_context_is_open(at->execution_context)) break;
#endif
    }
#if LV_USE_EXECUTION_CONTEXT
    at->execution_depth--;
    if(at->pending_delete) timeline_free(at);
#endif
}

static int32_t anim_timeline_path_cb(const lv_anim_t * a)
{
    /* Directly map original timestamps to avoid loss of accuracy */
    return lv_map(a->act_time, 0, a->duration, a->start_value, a->end_value);
}

static void anim_timeline_exec_cb(void * var, int32_t v)
{
    lv_anim_timeline_t * at = var;
    anim_timeline_set_act_time(at, v);
}

#if LV_USE_EXECUTION_CONTEXT
static void timeline_free(lv_anim_timeline_t * at)
{
    lv_anim_timeline_t ** link = &context_timelines;
    while(*link && *link != at) link = &(*link)->context_next;
    if(*link) *link = at->context_next;
    lv_execution_context_t owner = at->execution_context;
    for(uint32_t i = 0; i < at->anim_dsc_cnt; i++)
        lv_execution_context_release(at->anim_dsc[i].anim.execution_context);
    lv_free(at->anim_dsc);
    lv_free(at);
    lv_execution_context_release(owner);
}

void lv_anim_timeline_cancel_context(lv_execution_context_t owner)
{
    lv_anim_timeline_t * at = context_timelines;
    while(at) {
        if(lv_execution_context_matches(at->execution_context, owner) && !at->pending_delete) {
            lv_anim_timeline_delete(at);
            at = context_timelines;
            continue;
        }
        /*Shared timelines retain only entries belonging to surviving owners.*/
        uint32_t kept = 0;
        for(uint32_t i = 0; i < at->anim_dsc_cnt; i++) {
            if(lv_execution_context_matches(at->anim_dsc[i].anim.execution_context, owner))
                lv_execution_context_release(at->anim_dsc[i].anim.execution_context);
            else at->anim_dsc[kept++] = at->anim_dsc[i];
        }
        at->anim_dsc_cnt = kept;
        at = at->context_next;
    }
}

void lv_anim_timeline_context_deinit(void)
{
    while(context_timelines) lv_anim_timeline_delete(context_timelines);
}

static bool timeline_entry_is_open(lv_anim_timeline_t * at, const lv_anim_t * a)
{
    return !at->pending_delete && lv_execution_context_is_open(at->execution_context) &&
           lv_execution_context_is_open(a->execution_context);
}

static void exec_anim_owned(lv_anim_timeline_t * at, lv_anim_t * a, int32_t v)
{
    if(a->exec_cb) a->exec_cb(a->var, v);
    if(timeline_entry_is_open(at, a) && a->custom_exec_cb) a->custom_exec_cb(a, v);
}
#else
static void exec_anim(lv_anim_t * a, int32_t v)
{

    if(a->exec_cb) {
        a->exec_cb(a->var, v);
    }
    if(a->custom_exec_cb) {
        a->custom_exec_cb(a, v);
    }
}
#endif
