// v0.5.0 — device-local display_mode state machine. Owns the persona ↔ buddy
// toggle, NVS persistence, gesture detection (bottom-left 120×120, 800ms long
// press), 800ms in-press visual confirmation, evt:mode_changed emit.
#ifndef DISPLAY_MODE_H
#define DISPLAY_MODE_H

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DISPLAY_MODE_PERSONA = 0,
    DISPLAY_MODE_BUDDY   = 1,
} display_mode_t;

// Initialize: read NVS for last mode (default PERSONA), pre-create the 800ms
// flash overlay on lv_layer_sys (above all screens). Call after lv_init().
void display_mode_init(void);

display_mode_t display_mode_get(void);
const char* display_mode_name(display_mode_t mode);

// Switch to opposite mode. Persists to NVS, fades the screen, emits
// evt:mode_changed. Caller passes both screens since this module doesn't own
// either (face_screen lives in face_demo, buddy screens live in main.cpp).
void display_mode_toggle(lv_obj_t* face_screen, lv_obj_t* buddy_screen,
                         const char* trigger);

// Apply current mode without toggling — used for boot transition. animated=true
// fades 500ms, false snaps. Doesn't persist or emit event.
void display_mode_apply(lv_obj_t* face_screen, lv_obj_t* buddy_screen,
                        bool animated);

// Active poll for in-press visual feedback. Call from main loop with current
// touch state. At 800ms threshold while pressing in bottom-left zone, briefly
// flashes a corner outline to confirm "release now to switch".
void display_mode_poll_press_feedback(bool pressing, int16_t x, int16_t y,
                                      unsigned long press_duration_ms);

// Bottom-left 120×120 zone classifier (used by main.cpp's release handler).
bool display_mode_is_toggle_zone(int16_t x, int16_t y);

// 5-zone classifier for evt:long_press (top_left/top_right/bottom_left/
// bottom_right/center).
const char* display_mode_classify_zone(int16_t x, int16_t y);

#ifdef __cplusplus
}
#endif
#endif
