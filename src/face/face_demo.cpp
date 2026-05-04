// See face_demo.h for design notes.
#include "face_demo.h"
#include "xq_face.h"
#include "xq_arcs.h"
#include <Arduino.h>

static lv_obj_t* s_face_screen = nullptr;
static xq_face_t* s_face = nullptr;

// Diagnostic state
static bool s_diag_active = false;
enum diag_phase { PH_CAROUSEL = 0, PH_ARC_PLAY, PH_ARC_GAP };
static diag_phase s_phase = PH_CAROUSEL;
static int s_phase_idx = 0;
static unsigned long s_phase_started_ms = 0;

static constexpr unsigned long CAROUSEL_DWELL_MS = 1500;
static constexpr unsigned long ARC_GAP_MS = 1000;
static constexpr int FACE_GESTURE_X_MIN = 480 - 60;
static constexpr int FACE_GESTURE_Y_MAX = 60;
static constexpr unsigned long DIAG_LONG_PRESS_MS = 2000;

void face_demo_init(void) {
    if (s_face_screen) return;
    s_face_screen = lv_obj_create(NULL);                 // top-level screen
    lv_obj_remove_style_all(s_face_screen);
    lv_obj_set_size(s_face_screen, 480, 480);
    lv_obj_set_style_bg_color(s_face_screen, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(s_face_screen, LV_OPA_COVER, 0);
    lv_obj_remove_flag(s_face_screen, LV_OBJ_FLAG_SCROLLABLE);
    s_face = xq_face_create(s_face_screen);
}

lv_obj_t*  face_demo_get_screen(void) { return s_face_screen; }
xq_face_t* face_demo_get_face(void)   { return s_face; }

// ---- Diagnostic ----

bool face_demo_diag_is_active(void) { return s_diag_active; }

static void start_carousel(int idx) {
    s_phase = PH_CAROUSEL;
    s_phase_idx = idx % (int)XQ_EMOTION_COUNT;
    if (s_face) xq_face_set_emotion(s_face, (xq_emotion_t)s_phase_idx);
    s_phase_started_ms = millis();
}

static void start_arc(int idx) {
    s_phase = PH_ARC_PLAY;
    s_phase_idx = idx % (int)XQ_ARC_COUNT;
    if (s_face) xq_play_arc(s_face, (xq_arc_t)s_phase_idx);
    s_phase_started_ms = millis();
}

static void start_arc_gap(int next_arc_idx) {
    s_phase = PH_ARC_GAP;
    s_phase_idx = next_arc_idx;
    s_phase_started_ms = millis();
}

void face_demo_diag_enter(void) {
    if (!s_face_screen || s_diag_active) return;
    s_diag_active = true;
    start_carousel(0);
}

void face_demo_diag_exit(void) {
    if (!s_diag_active) return;
    if (s_face) xq_stop_arc(s_face);
    s_diag_active = false;
    // Note: don't change face emotion. Whatever was last shown stays. Mac's
    // next set_face will refresh.
}

void face_demo_diag_skip(void) {
    if (!s_diag_active) return;
    switch (s_phase) {
        case PH_CAROUSEL: {
            int next = s_phase_idx + 1;
            if (next >= (int)XQ_EMOTION_COUNT) start_arc(0);
            else start_carousel(next);
            break;
        }
        case PH_ARC_PLAY: {
            xq_stop_arc(s_face);
            int next = s_phase_idx + 1;
            if (next >= (int)XQ_ARC_COUNT) start_carousel(0);
            else start_arc_gap(next);
            break;
        }
        case PH_ARC_GAP: {
            int next = s_phase_idx;
            if (next >= (int)XQ_ARC_COUNT) start_carousel(0);
            else start_arc(next);
            break;
        }
    }
}

void face_demo_diag_tick(void) {
    if (!s_diag_active) return;
    unsigned long now = millis();
    switch (s_phase) {
        case PH_CAROUSEL:
            if (now - s_phase_started_ms >= CAROUSEL_DWELL_MS) {
                int next = s_phase_idx + 1;
                if (next >= (int)XQ_EMOTION_COUNT) start_arc(0);
                else start_carousel(next);
            }
            break;
        case PH_ARC_PLAY:
            if (!xq_arc_is_running(s_face)) {
                int next = s_phase_idx + 1;
                if (next >= (int)XQ_ARC_COUNT) start_carousel(0);
                else start_arc_gap(next);
            }
            break;
        case PH_ARC_GAP:
            if (now - s_phase_started_ms >= ARC_GAP_MS) {
                if (s_phase_idx >= (int)XQ_ARC_COUNT) start_carousel(0);
                else start_arc(s_phase_idx);
            }
            break;
    }
}

bool face_demo_is_diag_gesture(int16_t press_x, int16_t press_y,
                               unsigned long press_duration_ms) {
    if (press_duration_ms < DIAG_LONG_PRESS_MS) return false;
    if (press_x < FACE_GESTURE_X_MIN || press_x >= 480) return false;
    if (press_y < 0 || press_y > FACE_GESTURE_Y_MAX) return false;
    return true;
}
