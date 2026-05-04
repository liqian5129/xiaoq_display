// Owns the persona face_screen (lv_obj) + xq_face (animator). Pre-created at
// boot so display_mode can fade to it and main.cpp can drive it via set_face
// / play_arc handlers without lazy-alloc latency.
//
// Also hosts an optional diagnostic mode (16-emotion carousel + 6-arc loop)
// triggered by top-right 60×60 long-press ≥ 2s. While diagnostic is active,
// Mac's set_face / play_arc are ignored (sequencer drives the face).
#ifndef FACE_DEMO_H
#define FACE_DEMO_H

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct xq_face_s xq_face_t;

// Pre-create face_screen + xq_face. Idempotent. Call after lv_init() and
// before display_mode_apply().
void face_demo_init(void);
lv_obj_t*  face_demo_get_screen(void);
xq_face_t* face_demo_get_face(void);

// ---- Diagnostic carousel (offline QA) ----
bool face_demo_diag_is_active(void);
void face_demo_diag_enter(void);   // start sequencer; must be in persona mode for visual
void face_demo_diag_exit(void);    // stop sequencer; Mac regains control
void face_demo_diag_skip(void);    // tap during diagnostic advances one step
void face_demo_diag_tick(void);    // call from main loop

// Top-right gesture detector (separate from display_mode's bottom-left).
bool face_demo_is_diag_gesture(int16_t press_x, int16_t press_y,
                               unsigned long press_duration_ms);

#ifdef __cplusplus
}
#endif
#endif
