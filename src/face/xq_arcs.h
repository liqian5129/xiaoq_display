// Ported from buddy_emoji_handoff/lvgl/xiaoq_state_machine.h. Adds
// xq_arc_is_running() so the demo orchestrator can detect arc completion.
#ifndef XQ_ARCS_H
#define XQ_ARCS_H

#include "xq_face.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    XQ_ARC_MORNING = 0,
    XQ_ARC_PAT,
    XQ_ARC_TEASE,
    XQ_ARC_GOODNIGHT,
    XQ_ARC_NOTICED,
    XQ_ARC_COMFORT,
    XQ_ARC_COUNT
} xq_arc_t;

typedef struct {
    xq_emotion_t emotion;
    uint32_t     hold_ms;
} xq_arc_step_t;

#define XQ_ARC_FOREVER 0xFFFFFFFFu
#define XQ_MAX_ARC_STEPS 8

typedef struct {
    const char*    name;
    uint8_t        step_count;
    xq_arc_step_t  steps[XQ_MAX_ARC_STEPS];
} xq_arc_def_t;

extern const xq_arc_def_t XQ_ARCS[XQ_ARC_COUNT];

// Protocol-side name table (lower_snake_case, matches xq_arcs.cpp's `name`
// field). Used by main.cpp's play_arc handler for name → enum lookup.
extern const char* const XQ_ARC_NAMES[XQ_ARC_COUNT];

bool xq_arc_from_name(const char* name, xq_arc_t* out);

void xq_play_arc(xq_face_t* face, xq_arc_t arc);
void xq_stop_arc(xq_face_t* face);
bool xq_arc_is_running(const xq_face_t* face);

#ifdef __cplusplus
}
#endif
#endif
