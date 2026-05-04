// See display_mode.h for design notes.
#include "display_mode.h"
#include <Arduino.h>
#include <ArduinoJson.h>
#include <string.h>

// NOTE: per-user preference, mode is NOT persisted across reboots. Every
// boot starts in persona. The toggle still works at runtime.

static constexpr int SCREEN_W = 480;
static constexpr int SCREEN_H = 480;
static constexpr int ZONE_W = 120;
static constexpr int ZONE_H = 120;
static constexpr unsigned long LONG_PRESS_MS = 800;
static constexpr unsigned long FLASH_HOLD_MS = 120;

static display_mode_t s_mode = DISPLAY_MODE_PERSONA;

// Flash overlay lives on lv_layer_sys so it's visible even when persona mode
// hides lv_layer_top (which holds buddy's pip/tokens/log overlays).
static lv_obj_t* s_flash_overlay = nullptr;
static bool s_flash_triggered_this_press = false;
static unsigned long s_flash_show_until_ms = 0;

static void emit_mode_changed(display_mode_t m, const char* trigger) {
    JsonDocument doc;
    doc["evt"] = "mode_changed";
    doc["mode"] = (m == DISPLAY_MODE_BUDDY) ? "buddy" : "persona";
    doc["trigger"] = trigger ? trigger : "?";
    serializeJson(doc, Serial);
    Serial.write('\n');
    Serial.flush();
}

void display_mode_init(void) {
    s_mode = DISPLAY_MODE_PERSONA;  // always boot in persona — see top of file

    if (!s_flash_overlay) {
        s_flash_overlay = lv_obj_create(lv_layer_sys());
        lv_obj_remove_style_all(s_flash_overlay);
        lv_obj_set_size(s_flash_overlay, ZONE_W, ZONE_H);
        lv_obj_set_pos(s_flash_overlay, 0, SCREEN_H - ZONE_H);
        lv_obj_set_style_bg_color(s_flash_overlay, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_bg_opa(s_flash_overlay, LV_OPA_30, 0);
        lv_obj_set_style_border_color(s_flash_overlay, lv_color_hex(0xFFFFFF), 0);
        lv_obj_set_style_border_width(s_flash_overlay, 3, 0);
        lv_obj_set_style_border_opa(s_flash_overlay, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(s_flash_overlay, 12, 0);
        lv_obj_remove_flag(s_flash_overlay, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_remove_flag(s_flash_overlay, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(s_flash_overlay, LV_OBJ_FLAG_HIDDEN);
    }
}

display_mode_t display_mode_get(void) { return s_mode; }

const char* display_mode_name(display_mode_t mode) {
    return (mode == DISPLAY_MODE_BUDDY) ? "buddy" : "persona";
}

bool display_mode_is_toggle_zone(int16_t x, int16_t y) {
    return (x >= 0 && x < ZONE_W && y >= (SCREEN_H - ZONE_H) && y < SCREEN_H);
}

const char* display_mode_classify_zone(int16_t x, int16_t y) {
    bool top    = (y < ZONE_H);
    bool bottom = (y >= SCREEN_H - ZONE_H);
    bool left   = (x < ZONE_W);
    bool right  = (x >= SCREEN_W - ZONE_W);
    if (top && left)    return "top_left";
    if (top && right)   return "top_right";
    if (bottom && left) return "bottom_left";
    if (bottom && right) return "bottom_right";
    return "center";
}

static void apply_layers(display_mode_t m) {
    // lv_layer_top holds buddy overlays (pip, tokens, activity log). Use the
    // OPA style instead of LV_OBJ_FLAG_HIDDEN — LVGL's lv_obj_remove_flag()
    // unconditionally calls lv_obj_mark_layout_as_dirty(get_parent(obj)) on
    // HIDDEN removal, but lv_layer_top() has no parent → NULL deref → crash
    // (LoadProhibited at obj->layout_inv = 1, EXCVADDR=0x2a). Setting opa
    // doesn't trigger layout dirty, so it's safe on root layers. Cascading
    // opa makes all children invisible too.
    if (m == DISPLAY_MODE_PERSONA) {
        lv_obj_set_style_opa(lv_layer_top(), LV_OPA_TRANSP, 0);
    } else {
        lv_obj_set_style_opa(lv_layer_top(), LV_OPA_COVER, 0);
    }
}

void display_mode_apply(lv_obj_t* face_screen, lv_obj_t* buddy_screen,
                        bool animated) {
    lv_obj_t* target = (s_mode == DISPLAY_MODE_PERSONA) ? face_screen : buddy_screen;
    if (!target) return;
    apply_layers(s_mode);
    if (animated) {
        // Snap-load + force synchronous full refresh so the new screen is drawn in
// one burst instead of spread across multiple lv_task_handler() ticks at
// 5ms each. Without this, the user sees a 1-2s black/partial state on
// persona → buddy because buddy's screen has heavy content (GIF, multiple
// labels, breathing animations) that takes many partial-render chunks.
lv_screen_load(target);
lv_refr_now(NULL);
    } else {
        lv_screen_load(target);
    }
}

void display_mode_toggle(lv_obj_t* face_screen, lv_obj_t* buddy_screen,
                         const char* trigger) {
    s_mode = (s_mode == DISPLAY_MODE_PERSONA) ? DISPLAY_MODE_BUDDY : DISPLAY_MODE_PERSONA;
    apply_layers(s_mode);
    lv_obj_t* target = (s_mode == DISPLAY_MODE_PERSONA) ? face_screen : buddy_screen;
    if (target) {
        // Snap-load + force synchronous refresh so the swap is immediate
        // instead of spread across multiple lv_task_handler() ticks (5ms each).
        lv_screen_load(target);
        lv_refr_now(NULL);
    }
    emit_mode_changed(s_mode, trigger);
}

void display_mode_poll_press_feedback(bool pressing, int16_t x, int16_t y,
                                      unsigned long press_duration_ms) {
    unsigned long now = millis();

    if (!pressing) {
        // Press ended — clear state for next press.
        s_flash_triggered_this_press = false;
        if (s_flash_overlay) {
            lv_obj_add_flag(s_flash_overlay, LV_OBJ_FLAG_HIDDEN);
        }
        return;
    }

    // Crossed 800ms threshold inside the toggle zone — flash once per press.
    if (!s_flash_triggered_this_press
        && press_duration_ms >= LONG_PRESS_MS
        && display_mode_is_toggle_zone(x, y)
        && s_flash_overlay) {
        lv_obj_remove_flag(s_flash_overlay, LV_OBJ_FLAG_HIDDEN);
        s_flash_show_until_ms = now + FLASH_HOLD_MS;
        s_flash_triggered_this_press = true;
    }

    // Auto-hide flash after FLASH_HOLD_MS even if still pressing.
    if (s_flash_triggered_this_press
        && s_flash_overlay
        && (long)(now - s_flash_show_until_ms) >= 0) {
        lv_obj_add_flag(s_flash_overlay, LV_OBJ_FLAG_HIDDEN);
    }
}
