/**
 * @file xiaoq_state_machine.c
 * @brief Scripted emotion arcs, driven by lv_timer.
 */
#include "xiaoq_state_machine.h"
#include <stdlib.h>

const xq_arc_def_t XQ_ARCS[XQ_ARC_COUNT] = {
    /* MORNING — wake → focus → content */
    { "morning", 6, {
        { XQ_SLEEP,        1100 },
        { XQ_SLEEPY,       1100 },
        { XQ_SURPRISED,     900 },
        { XQ_FOCUS,        1100 },
        { XQ_CONTENT,      1100 },
        { XQ_WARM_SMILE,   1100 },
    }},
    /* PAT — moshou tou */
    { "pat", 6, {
        { XQ_NEUTRAL,       950 },
        { XQ_SURPRISED,     600 },
        { XQ_BLUSH,        1000 },
        { XQ_WARM_SMILE,    900 },
        { XQ_LOVE,         1000 },
        { XQ_CONTENT,       950 },
    }},
    /* TEASE */
    { "tease", 5, {
        { XQ_NEUTRAL,       600 },
        { XQ_SIDE_EYE,      900 },
        { XQ_SMIRK,         900 },
        { XQ_WINK,          800 },
        { XQ_CONTENT,       950 },
    }},
    /* GOODNIGHT */
    { "goodnight", 5, {
        { XQ_WARM_SMILE,   1100 },
        { XQ_CONTENT,      1100 },
        { XQ_LISTEN,       1100 },
        { XQ_SLEEPY,       1100 },
        { XQ_SLEEP,        XQ_ARC_FOREVER },
    }},
    /* NOTICED */
    { "noticed", 5, {
        { XQ_IDLE_WATCH,    950 },
        { XQ_PEEK,          800 },
        { XQ_SURPRISED,     500 },
        { XQ_BLUSH,        1000 },
        { XQ_WARM_SMILE,    950 },
    }},
    /* COMFORT */
    { "comfort", 4, {
        { XQ_LISTEN,       1200 },
        { XQ_COMFORT,      1500 },
        { XQ_WARM_SMILE,   1200 },
        { XQ_CONTENT,      1200 },
    }},
};

/* Minimal runner — engineer can extend with cancellation, callbacks, etc. */
typedef struct {
    xq_face_t*    face;
    const xq_arc_def_t* arc;
    uint8_t       idx;
    lv_timer_t*   timer;
} arc_ctx_t;

static arc_ctx_t s_active = {0};

static void arc_step_cb(lv_timer_t* t) {
    arc_ctx_t* c = (arc_ctx_t*)t->user_data;
    if (c->idx >= c->arc->step_count) {
        lv_timer_del(t);
        c->timer = NULL;
        return;
    }
    const xq_arc_step_t* s = &c->arc->steps[c->idx++];
    xq_face_set_emotion(c->face, s->emotion);
    if (s->hold_ms == XQ_ARC_FOREVER || c->idx >= c->arc->step_count) {
        lv_timer_del(t);
        c->timer = NULL;
        return;
    }
    lv_timer_set_period(t, s->hold_ms);
}

void xq_play_arc(xq_face_t* face, xq_arc_t arc) {
    if (arc >= XQ_ARC_COUNT) return;
    xq_stop_arc(face);
    s_active.face = face;
    s_active.arc  = &XQ_ARCS[arc];
    s_active.idx  = 0;
    s_active.timer = lv_timer_create(arc_step_cb, 1, &s_active);
}

void xq_stop_arc(xq_face_t* face) {
    (void)face;
    if (s_active.timer) {
        lv_timer_del(s_active.timer);
        s_active.timer = NULL;
    }
}
