/**
 * @file xiaoq_state_machine.h
 * @brief 小Q scripted emotion arcs.
 */
#ifndef XIAOQ_STATE_MACHINE_H
#define XIAOQ_STATE_MACHINE_H

#include "xiaoq_emotions.h"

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
    uint32_t     hold_ms;       /* 0xFFFFFFFF = stay forever */
} xq_arc_step_t;

#define XQ_ARC_FOREVER 0xFFFFFFFFu
#define XQ_MAX_ARC_STEPS 8

typedef struct {
    const char*         name;
    uint8_t             step_count;
    xq_arc_step_t       steps[XQ_MAX_ARC_STEPS];
} xq_arc_def_t;

extern const xq_arc_def_t XQ_ARCS[XQ_ARC_COUNT];

void xq_play_arc(xq_face_t* face, xq_arc_t arc);
void xq_stop_arc(xq_face_t* face);

#ifdef __cplusplus
}
#endif
#endif
