// Step 3 — state machine + 6 placeholder screens + full command set.
// Pixel character art comes in Step 4; here we use colored backgrounds + text labels
// + simple shapes so the protocol/state plumbing can be exercised end-to-end.
//
// See ~/playground/lelamp_runtime/dev-protocol.md (v0.2.0) for the wire contract
// and ~/playground/lelamp_runtime/dev-implementation-plan.md §2 for state visuals.

#include <Arduino.h>
#include <Wire.h>
#include <ArduinoJson.h>
#include <lvgl.h>
#include "Arduino_GFX_Library.h"
#include "TouchDrvGT911.hpp"
#include "assets/clawd_gifs.h"
#include "assets/fonts/jb_mono.h"

// DIRECT_RENDER_MODE pushes the whole 460KB framebuffer every loop iteration —
// fine for static UI but tears badly with animated GIFs. Disabled in favor of
// LVGL partial rendering: only changed regions hit GFX.
// #define DIRECT_RENDER_MODE

static const char *FW_VERSION = "0.3.0";  // bumped: supports set_session_pips
static const char *DEVICE_ID = "lelamp-display-01";
static constexpr uint16_t LINE_BUF_MAX = 1024;
static constexpr uint16_t TEXT_MAX_LEN = 200;
static constexpr uint16_t PROMPT_ID_MAX = 64;

// ---- State machine -----------------------------------------------------------------
enum DeviceState {
  ST_BOOT      = 0,
  ST_SLEEP     = 1,
  ST_IDLE      = 2,
  ST_BUSY      = 3,
  ST_ATTENTION = 4,
  ST_FAILED    = 5,
  ST_CELEBRATE = 6,
  ST_COUNT
};

static DeviceState current_state = ST_BOOT;
static unsigned long state_entered_ms = 0;
static char current_prompt_id[PROMPT_ID_MAX] = {0};

// One screen per state. lv_screen_load() switches between them.
static lv_obj_t *screens[ST_COUNT] = {0};
static lv_obj_t *subtitle_labels[ST_COUNT] = {0};
static lv_obj_t *meta_labels[ST_COUNT] = {0};

// Cached subtitle/meta text — applied to the active screen on transitions.
static char g_subtitle[TEXT_MAX_LEN + 1] = {0};
static char g_meta[TEXT_MAX_LEN + 1] = {0};

// busy-specific
static lv_obj_t *busy_arc = nullptr;
static lv_obj_t *busy_pct_label = nullptr;

// attention-specific
static lv_obj_t *attn_tool_label = nullptr;
static lv_obj_t *attn_cmd_label = nullptr;
static lv_obj_t *attn_desc_label = nullptr;  // session context line (e.g. originating prompt)

// Animation targets (Phase D)
static lv_obj_t *attention_border = nullptr;     // border ring on attention — pulses 0.5Hz
static lv_obj_t *badge_dots[ST_COUNT] = {0};     // top-left dot per state — idle/busy breathe
static lv_obj_t *character_gifs[ST_COUNT] = {0}; // GIF per state — failed shakes its character

// Session pips — protocol v0.3.0 set_session_pips. Live on lv_layer_top so
// they overlay every screen; full-replace on each command, max 6 visible
// (slot 5 becomes "5+" overflow text when N > 6).
static constexpr int MAX_PIPS = 6;
static lv_obj_t *pip_dots[MAX_PIPS] = {0};
static lv_obj_t *pip_overflow_label = nullptr;
static bool pip_any_attention_prev = false;

// celebrate-specific — 8 vertical color stripes that pulse on entry.
// Per design_v2 device.jsx CelebrateBurst (rotation skipped — vertical reads fine).
static lv_obj_t *celebrate_stripes[8] = {0};
static const uint32_t CELEBRATE_STRIPE_COLORS[8] = {
  0xcc785c, 0xf59e0b, 0x4ade80, 0x06b6d4,
  0x3b82f6, 0xa855f7, 0xcc785c, 0xf59e0b,
};

// ---- Display / touch hardware ------------------------------------------------------
static TouchDrvGT911 GT911;
static int16_t touch_raw_x[5], touch_raw_y[5];

static uint32_t screenWidth, screenHeight, bufSize;
static lv_display_t *disp;
static lv_color_t *disp_draw_buf;

static volatile int16_t last_touch_x = -1, last_touch_y = -1;
static volatile bool touch_active = false;

// Touch event tracking (for evt:tap detection — non-button releases).
static bool was_pressed = false;
static int16_t press_x = 0, press_y = 0;
static unsigned long press_started_ms = 0;
static unsigned long last_press_duration_ms = 0;
static volatile bool tap_pending = false;
static int16_t tap_x = 0, tap_y = 0;
static bool touch_consumed_by_button = false;

// Session timestamps (used by both protocol layer and state-timeout layer —
// declared up here so poll_state_timers can read last_cmd_ms).
static unsigned long last_ready_ms = 0;
static unsigned long last_cmd_ms = 0;

// Demo mode (long-press top-left corner): device-driven state cycle for video
// shoots / showcases without a Mac. Mac commands always preempt.
static bool demo_mode = false;
static unsigned long demo_last_advance_ms = 0;
static int demo_busy_progress = 0;
static constexpr int DEMO_CORNER_SIZE = 60;
static constexpr unsigned long DEMO_LONG_PRESS_MS = 2000;
static constexpr unsigned long DEMO_DWELL_MS = 8000;

// Backlight tracking (set_brightness binary on/off; PWM is Step 6).
static int current_brightness = 100;

static Arduino_XCA9554SWSPI *expander = new Arduino_XCA9554SWSPI(
    7, 0, 2, 1, &Wire, 0x20);

static Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
    17, 3, 46, 9,
    10, 11, 12, 13, 14,
    21, 8, 18, 45, 38, 39,
    40, 41, 42, 2, 1,
    1, 10, 8, 50,
    1, 10, 8, 20);

static Arduino_RGB_Display *gfx = new Arduino_RGB_Display(
    480, 480, rgbpanel, 0, true,
    expander, GFX_NOT_DEFINED,
    st7701_type1_init_operations, sizeof(st7701_type1_init_operations));

static uint32_t millis_cb(void) { return millis(); }

static void my_disp_flush(lv_display_t *d, const lv_area_t *area, uint8_t *px_map) {
#ifndef DIRECT_RENDER_MODE
  uint32_t w = lv_area_get_width(area);
  uint32_t h = lv_area_get_height(area);
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)px_map, w, h);
#endif
  lv_disp_flush_ready(d);
}

static void my_touchpad_read(lv_indev_t *indev, lv_indev_data_t *data) {
  uint8_t touched = GT911.getPoint(touch_raw_x, touch_raw_y, GT911.getSupportTouchPoint());
  if (touched > 0) {
    int16_t x = touch_raw_x[0];
    int16_t y = touch_raw_y[0];
    data->state = LV_INDEV_STATE_PR;
    data->point.x = x;
    data->point.y = y;
    last_touch_x = x;
    last_touch_y = y;
    touch_active = true;
    if (!was_pressed) {
      press_x = x;
      press_y = y;
      press_started_ms = millis();
      was_pressed = true;
    }
  } else {
    data->state = LV_INDEV_STATE_REL;
    if (was_pressed) {
      last_press_duration_ms = millis() - press_started_ms;
      tap_pending = true;
      tap_x = last_touch_x;
      tap_y = last_touch_y;
      was_pressed = false;
    }
    touch_active = false;
  }
}

static void rounder_event_cb(lv_event_t *e) {
  lv_area_t *area = (lv_area_t *)lv_event_get_param(e);
  area->x1 = (area->x1 >> 1) << 1;
  area->y1 = (area->y1 >> 1) << 1;
  area->x2 = ((area->x2 >> 1) << 1) + 1;
  area->y2 = ((area->y2 >> 1) << 1) + 1;
}

// ---- Protocol output ---------------------------------------------------------------
static void send_json(JsonDocument &doc) {
  serializeJson(doc, Serial);
  Serial.write('\n');
  Serial.flush();
}

static void send_ack(const char *cmd, bool ok, const char *error, long seq) {
  JsonDocument doc;
  doc["ack"] = cmd ? cmd : "";
  doc["ok"] = ok;
  if (error) doc["error"] = error;
  if (seq >= 0) doc["seq"] = seq;
  send_json(doc);
}

static void send_ready(void) {
  JsonDocument doc;
  doc["evt"] = "ready";
  doc["fw_version"] = FW_VERSION;
  doc["device_id"] = DEVICE_ID;
  send_json(doc);
}

static void send_evt_approval(const char *id, const char *decision) {
  JsonDocument doc;
  doc["evt"] = "approval";
  doc["id"] = id;
  doc["decision"] = decision;
  send_json(doc);
}

static void send_evt_tap(int16_t x, int16_t y) {
  JsonDocument doc;
  doc["evt"] = "tap";
  doc["x"] = x;
  doc["y"] = y;
  send_json(doc);
}

// ---- Screen builders ---------------------------------------------------------------
//
// Each state has a dedicated screen, all created up-front. transition_to() just
// calls lv_screen_load() — no allocation in the hot path.
//
// Color rules (per dev-implementation-plan.md §2 + Q1 alignment):
//   sleep      — dark blue/purple, dim
//   idle       — warm neutral over dark
//   busy       — cool blue-tinted dark
//   attention  — warning orange #f59e0b border (slow breathing — Step 6)
//   failed     — error red #ef4444 border (steady)
//   celebrate  — short bright flash (auto-returns to idle in 1.5s)
//
// The big centered "[STATE]" text is a placeholder for the pixel Claude robot
// (Step 4 will replace it).

// ============================================================================
// design_v2 — Direction D split layout, paper cream bg.
// Layout: state badge top-left, time top-right, character zone left,
//         info column right, optional border ring.
// Per ../design_v2/rationale.md + device.jsx.
// ============================================================================

namespace theme {
  // Paper cream backdrop — Playdate-ish. Single tone across all 6 states;
  // mood/state is signaled by the character pose, badge dot color, border ring.
  // Original design_v2 spec: 0xf4ecd8 (paper cream).
  // Bumped warmer — design's pale cream reads too white on the IPS panel,
  // user wants more yellow. RGB shift: slight R up, G down a bit, B down a lot
  // to land in clear amber-cream territory.
  constexpr uint32_t BG          = 0xe8d49a;
  // Inverted text scale on light bg.
  constexpr uint32_t INK         = 0x1a1a1a;  // primary
  constexpr uint32_t TEXT_2      = 0x4a4a4a;  // secondary
  constexpr uint32_t TEXT_3      = 0x7a6a4a;  // letterspaced labels (NEXT, WORKING)
  // Light-bg variants of dividers / chip backgrounds (cream subtones).
  constexpr uint32_t DIVIDER     = 0xc8bda0;
  constexpr uint32_t CHIP_BG     = 0xeae0c8;

  // Accent palette (per plan §7.2, unchanged on light bg).
  // NOTE: trailing _C suffix avoids collision with GFX library color macros
  // (#define RED, GREEN, BLUE, ORANGE in Arduino_GFX.h).
  constexpr uint32_t ORANGE_C    = 0xcc785c;
  constexpr uint32_t AMBER_C     = 0xf59e0b;
  constexpr uint32_t RED_C       = 0xef4444;
  constexpr uint32_t GREEN_C     = 0x4ade80;
  constexpr uint32_t BLUE_C      = 0x3b82f6;
  constexpr uint32_t PURPLE_C    = 0xa855f7;
  constexpr uint32_t SLEEP_DIM   = 0x6a7a9e;  // sleep accent — cool blue gray
}

// ---- Per-state layout helpers --------------------------------------------------

static lv_obj_t *new_screen(void) {
  lv_obj_t *scr = lv_obj_create(NULL);
  lv_obj_set_style_bg_color(scr, lv_color_hex(theme::BG), 0);
  lv_obj_set_style_pad_all(scr, 0, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
  return scr;
}

// Top-left state badge: 8px dot (accent) + uppercase label "IDLE" / "BUSY" / etc.
// Per design_v2 device.jsx: 14pt, letterspacing 0.14em, weight 600.
// Returns the dot so callers can store it for breathing animations.
static lv_obj_t *add_state_badge(lv_obj_t *scr, const char *label, uint32_t accent) {
  lv_obj_t *dot = lv_obj_create(scr);
  lv_obj_remove_style_all(dot);
  lv_obj_set_size(dot, 8, 8);
  lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(dot, lv_color_hex(accent), 0);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
  lv_obj_set_pos(dot, 32, 32);

  lv_obj_t *lbl = lv_label_create(scr);
  lv_label_set_text(lbl, label);
  lv_obj_set_style_text_color(lbl, lv_color_hex(accent), 0);
  lv_obj_set_style_text_font(lbl, &jb_mono_14, 0);
  lv_obj_set_style_text_letter_space(lbl, 2, 0);  // ≈0.14em at 14pt
  lv_obj_set_pos(lbl, 48, 28);
  return dot;
}

// Top-right time. Empty until RTC integration (Step 5f); the static "14:30"
// placeholder was misleading during real Claude-Code integration.
static void add_time(lv_obj_t *scr) {
  lv_obj_t *t = lv_label_create(scr);
  lv_label_set_text(t, "");
  lv_obj_set_style_text_color(t, lv_color_hex(theme::TEXT_2), 0);
  lv_obj_set_style_text_font(t, &jb_mono_14, 0);
  lv_obj_align(t, LV_ALIGN_TOP_RIGHT, -32, 30);
}

// Character zone — Clawd GIF, 160×160 native (cropped tight around character
// upstream, so Clawd already fills ~50% of the frame — no LVGL scaling needed).
// Position pushes widget up so character center sits in the upper-middle of
// the screen, leaving room for buttons/info on the right.
// Returns the GIF widget so callers can store it for state-specific animations
// (e.g. failed entry shake).
static lv_obj_t *add_character_gif(lv_obj_t *scr, const lv_image_dsc_t *gif_src) {
  lv_obj_t *gif = lv_gif_create(scr);
  lv_gif_set_src(gif, gif_src);
  lv_obj_set_pos(gif, 40, 100);
  lv_obj_clear_flag(gif, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_opa(gif, LV_OPA_TRANSP, 0);
  return gif;
}

// 8px ring at screen edges. Used by attention (amber) and failed (red).
// Returns the border so callers can pulse it (attention only).
static lv_obj_t *add_border(lv_obj_t *scr, uint32_t color) {
  lv_obj_t *border = lv_obj_create(scr);
  lv_obj_remove_style_all(border);
  lv_obj_set_size(border, 480, 480);
  lv_obj_set_style_border_color(border, lv_color_hex(color), 0);
  lv_obj_set_style_border_width(border, 8, 0);
  lv_obj_set_style_border_opa(border, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(border, 0, 0);
  lv_obj_set_style_bg_opa(border, LV_OPA_TRANSP, 0);
  lv_obj_clear_flag(border, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_align(border, LV_ALIGN_CENTER, 0, 0);
  return border;
}

// Right-column letterspaced label like "WORKING" / "NEXT" / "NEEDS YOU".
static lv_obj_t *info_kicker(lv_obj_t *scr, const char *text, uint32_t color, int x, int y) {
  lv_obj_t *l = lv_label_create(scr);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  lv_obj_set_style_text_font(l, &jb_mono_11, 0);
  lv_obj_set_style_text_letter_space(l, 2, 0);
  lv_obj_set_pos(l, x, y);
  return l;
}

// Right-column hero text (state's primary headline). 22pt INK.
static lv_obj_t *info_hero(lv_obj_t *scr, const char *text, int x, int y, int w) {
  lv_obj_t *l = lv_label_create(scr);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(l, w);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_color(l, lv_color_hex(theme::INK), 0);
  lv_obj_set_style_text_font(l, &jb_mono_22, 0);
  lv_obj_set_pos(l, x, y);
  return l;
}

// Right-column body line. 14pt TEXT_2.
static lv_obj_t *info_body(lv_obj_t *scr, const char *text, int x, int y, int w,
                           uint32_t color = theme::TEXT_2) {
  lv_obj_t *l = lv_label_create(scr);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(l, w);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  lv_obj_set_style_text_font(l, &jb_mono_14, 0);
  lv_obj_set_pos(l, x, y);
  return l;
}

static void info_divider(lv_obj_t *scr, int x, int y, int w) {
  lv_obj_t *d = lv_obj_create(scr);
  lv_obj_remove_style_all(d);
  lv_obj_set_size(d, w, 1);
  lv_obj_set_style_bg_color(d, lv_color_hex(theme::DIVIDER), 0);
  lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
  lv_obj_set_pos(d, x, y);
}

// ---- Boot screen (shown only at startup before first state command) ------

static void build_boot_screen(void) {
  lv_obj_t *scr = new_screen();
  lv_obj_t *t = lv_label_create(scr);
  lv_label_set_text(t, "lelamp_display");
  lv_obj_set_style_text_color(t, lv_color_hex(theme::INK), 0);
  lv_obj_set_style_text_font(t, &jb_mono_22, 0);
  lv_obj_align(t, LV_ALIGN_CENTER, 0, -10);

  lv_obj_t *bar = lv_obj_create(scr);
  lv_obj_remove_style_all(bar);
  lv_obj_set_size(bar, 64, 2);
  lv_obj_set_style_bg_color(bar, lv_color_hex(theme::ORANGE_C), 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
  lv_obj_align(bar, LV_ALIGN_CENTER, 0, 24);

  screens[ST_BOOT] = scr;
}

// ---- Sleep ---------------------------------------------------------------

static void build_sleep_screen(void) {
  lv_obj_t *scr = new_screen();
  badge_dots[ST_SLEEP] = add_state_badge(scr, "SLEEP", theme::SLEEP_DIM);
  add_time(scr);
  character_gifs[ST_SLEEP] = add_character_gif(scr, &clawd_sleep_gif);

  // subtitle / meta drive the visible right-column content. Empty by default;
  // Mac populates via set_text. Demo mode also writes here.
  lv_obj_t *sub = lv_label_create(scr);
  lv_label_set_long_mode(sub, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(sub, 200);
  lv_label_set_text(sub, "");
  lv_obj_set_style_text_color(sub, lv_color_hex(theme::SLEEP_DIM), 0);
  lv_obj_set_style_text_font(sub, &jb_mono_22, 0);
  lv_obj_set_pos(sub, 250, 180);
  subtitle_labels[ST_SLEEP] = sub;

  lv_obj_t *meta = info_body(scr, "", 250, 240, 200, theme::TEXT_3);
  meta_labels[ST_SLEEP] = meta;

  screens[ST_SLEEP] = scr;
}

// ---- Idle — subtitle (hero) + meta (sub-line) ----------------------------
//
// Note: the design has a big clock + date + NEXT event slot, but only subtitle
// and meta are reachable via the protocol. Hardcoded date / next-event text
// removed for real-Mac integration; Mac drives the visible info via set_text.

static void build_idle_screen(void) {
  lv_obj_t *scr = new_screen();
  badge_dots[ST_IDLE] = add_state_badge(scr, "IDLE", theme::ORANGE_C);
  add_time(scr);
  character_gifs[ST_IDLE] = add_character_gif(scr, &clawd_idle_gif);

  // subtitle — primary hero line (empty until Mac sets it).
  lv_obj_t *sub = lv_label_create(scr);
  lv_label_set_long_mode(sub, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(sub, 200);
  lv_label_set_text(sub, "");
  lv_obj_set_style_text_color(sub, lv_color_hex(theme::INK), 0);
  lv_obj_set_style_text_font(sub, &jb_mono_22, 0);
  lv_obj_set_pos(sub, 250, 160);
  subtitle_labels[ST_IDLE] = sub;

  // meta — secondary line.
  lv_obj_t *meta = info_body(scr, "", 250, 220, 200, theme::TEXT_2);
  meta_labels[ST_IDLE] = meta;

  screens[ST_IDLE] = scr;
}

// ---- Busy — WORKING + subtitle + progress bar + tokens/edits -------------

static void build_busy_screen(void) {
  lv_obj_t *scr = new_screen();
  badge_dots[ST_BUSY] = add_state_badge(scr, "BUSY", theme::BLUE_C);
  add_time(scr);
  character_gifs[ST_BUSY] = add_character_gif(scr, &clawd_busy_gif);

  info_kicker(scr, "WORKING", theme::BLUE_C, 250, 110);

  // subtitle = current task headline (e.g. "refactor auth.ts")
  lv_obj_t *sub = info_hero(scr, "refactor auth.ts", 250, 134, 200);
  subtitle_labels[ST_BUSY] = sub;

  // Linear progress bar (LVGL bar) — 200×4, blue indicator on track tint.
  busy_arc = lv_bar_create(scr);  // we keep the global name `busy_arc`
                                   // but it's now a horizontal bar.
  lv_obj_set_size(busy_arc, 200, 4);
  lv_obj_set_pos(busy_arc, 250, 220);
  lv_bar_set_range(busy_arc, 0, 100);
  lv_bar_set_value(busy_arc, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(busy_arc, lv_color_hex(theme::DIVIDER), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(busy_arc, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(busy_arc, 2, LV_PART_MAIN);
  lv_obj_set_style_bg_color(busy_arc, lv_color_hex(theme::BLUE_C), LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(busy_arc, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_radius(busy_arc, 2, LV_PART_INDICATOR);

  busy_pct_label = lv_label_create(scr);
  lv_label_set_text(busy_pct_label, "");
  lv_obj_set_style_text_color(busy_pct_label, lv_color_hex(theme::INK), 0);
  lv_obj_set_style_text_font(busy_pct_label, &jb_mono_11, 0);
  lv_obj_set_pos(busy_pct_label, 250, 232);

  // meta — settable via set_text. Constrained to info column (250..450) so
  // longer strings wrap inside instead of overflowing the right edge.
  lv_obj_t *meta = lv_label_create(scr);
  lv_label_set_long_mode(meta, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(meta, 200);
  lv_label_set_text(meta, "");
  lv_obj_set_style_text_color(meta, lv_color_hex(theme::TEXT_2), 0);
  lv_obj_set_style_text_font(meta, &jb_mono_14, 0);
  lv_obj_set_pos(meta, 250, 244);
  meta_labels[ST_BUSY] = meta;

  screens[ST_BUSY] = scr;
}

// ---- Attention — NEEDS YOU + TOOL · BASH + command box + ✓/✗ buttons -----

// Forward declarations for button handlers.
static void btn_yes_cb(lv_event_t *e);
static void btn_no_cb(lv_event_t *e);

static void build_attention_screen(void) {
  lv_obj_t *scr = new_screen();
  attention_border = add_border(scr, theme::AMBER_C);
  badge_dots[ST_ATTENTION] = add_state_badge(scr, "ATTN", theme::AMBER_C);
  add_time(scr);
  character_gifs[ST_ATTENTION] = add_character_gif(scr, &clawd_attention_gif);

  info_kicker(scr, "NEEDS YOU", theme::AMBER_C, 250, 110);

  // Tool label — populated by show_prompt. Empty until Mac sends one.
  attn_tool_label = lv_label_create(scr);
  lv_label_set_text(attn_tool_label, "");
  lv_obj_set_style_text_color(attn_tool_label, lv_color_hex(theme::AMBER_C), 0);
  lv_obj_set_style_text_font(attn_tool_label, &jb_mono_14, 0);
  lv_obj_set_style_text_letter_space(attn_tool_label, 2, 0);
  lv_obj_set_pos(attn_tool_label, 250, 134);

  // Command chip — soft amber tint, 1px amber border.
  lv_obj_t *cmd_chip = lv_obj_create(scr);
  lv_obj_remove_style_all(cmd_chip);
  lv_obj_set_size(cmd_chip, 200, 80);
  lv_obj_set_pos(cmd_chip, 250, 156);
  lv_obj_set_style_radius(cmd_chip, 6, 0);
  lv_obj_set_style_border_width(cmd_chip, 1, 0);
  lv_obj_set_style_border_color(cmd_chip, lv_color_hex(theme::AMBER_C), 0);
  lv_obj_set_style_border_opa(cmd_chip, LV_OPA_50, 0);
  lv_obj_set_style_bg_color(cmd_chip, lv_color_hex(theme::AMBER_C), 0);
  lv_obj_set_style_bg_opa(cmd_chip, LV_OPA_10, 0);
  lv_obj_set_style_pad_all(cmd_chip, 12, 0);
  lv_obj_clear_flag(cmd_chip, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(cmd_chip, LV_OBJ_FLAG_SCROLLABLE);

  attn_cmd_label = lv_label_create(cmd_chip);
  lv_label_set_long_mode(attn_cmd_label, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(attn_cmd_label, 176);
  lv_label_set_text(attn_cmd_label, "");
  lv_obj_set_style_text_color(attn_cmd_label, lv_color_hex(theme::INK), 0);
  lv_obj_set_style_text_font(attn_cmd_label, &jb_mono_14, 0);
  lv_obj_align(attn_cmd_label, LV_ALIGN_TOP_LEFT, 0, 0);

  // Desc — session context line (originating prompt or session label).
  // Smaller + muted so it doesn't compete with the command chip's content.
  attn_desc_label = lv_label_create(scr);
  lv_label_set_long_mode(attn_desc_label, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(attn_desc_label, 200);
  lv_label_set_text(attn_desc_label, "");
  lv_obj_set_style_text_color(attn_desc_label, lv_color_hex(theme::TEXT_3), 0);
  lv_obj_set_style_text_font(attn_desc_label, &jb_mono_14, 0);
  lv_obj_set_pos(attn_desc_label, 250, 244);

  // Bottom buttons — full width below outer padding.
  lv_obj_t *btn_no = lv_button_create(scr);
  lv_obj_set_size(btn_no, 196, 64);
  lv_obj_set_pos(btn_no, 32, 386);
  lv_obj_set_style_radius(btn_no, 10, 0);
  lv_obj_set_style_bg_color(btn_no, lv_color_hex(theme::RED_C), 0);
  lv_obj_set_style_bg_opa(btn_no, 0x15, 0);
  lv_obj_set_style_border_color(btn_no, lv_color_hex(theme::RED_C), 0);
  lv_obj_set_style_border_width(btn_no, 2, 0);
  lv_obj_add_event_cb(btn_no, btn_no_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t *no_label = lv_label_create(btn_no);
  lv_label_set_text(no_label, "DENY");
  lv_obj_set_style_text_color(no_label, lv_color_hex(theme::RED_C), 0);
  lv_obj_set_style_text_font(no_label, &jb_mono_14, 0);
  lv_obj_set_style_text_letter_space(no_label, 2, 0);
  lv_obj_center(no_label);

  lv_obj_t *btn_yes = lv_button_create(scr);
  lv_obj_set_size(btn_yes, 196, 64);
  lv_obj_set_pos(btn_yes, 252, 386);
  lv_obj_set_style_radius(btn_yes, 10, 0);
  lv_obj_set_style_bg_color(btn_yes, lv_color_hex(theme::GREEN_C), 0);
  lv_obj_set_style_bg_opa(btn_yes, 0x15, 0);
  lv_obj_set_style_border_color(btn_yes, lv_color_hex(theme::GREEN_C), 0);
  lv_obj_set_style_border_width(btn_yes, 2, 0);
  lv_obj_add_event_cb(btn_yes, btn_yes_cb, LV_EVENT_CLICKED, NULL);
  lv_obj_t *yes_label = lv_label_create(btn_yes);
  lv_label_set_text(yes_label, "ALLOW");
  lv_obj_set_style_text_color(yes_label, lv_color_hex(theme::GREEN_C), 0);
  lv_obj_set_style_text_font(yes_label, &jb_mono_14, 0);
  lv_obj_set_style_text_letter_space(yes_label, 2, 0);
  lv_obj_center(yes_label);

  // attention has no subtitle/meta (info is in the chip + buttons).
  subtitle_labels[ST_ATTENTION] = nullptr;
  meta_labels[ST_ATTENTION] = nullptr;

  screens[ST_ATTENTION] = scr;
}

// ---- Failed — FAILED + hero text + tests failing + EXIT ------------------

static void build_failed_screen(void) {
  lv_obj_t *scr = new_screen();
  add_border(scr, theme::RED_C);
  badge_dots[ST_FAILED] = add_state_badge(scr, "FAIL", theme::RED_C);
  add_time(scr);
  character_gifs[ST_FAILED] = add_character_gif(scr, &clawd_failed_gif);

  info_kicker(scr, "FAILED", theme::RED_C, 250, 110);

  // subtitle = error headline (e.g. "build broke")
  lv_obj_t *sub = info_hero(scr, "build broke", 250, 134, 200);
  subtitle_labels[ST_FAILED] = sub;

  info_divider(scr, 250, 192, 64);

  // meta — settable via set_text (e.g. error type / exit code).
  lv_obj_t *meta = lv_label_create(scr);
  lv_label_set_text(meta, "");
  lv_obj_set_style_text_color(meta, lv_color_hex(theme::TEXT_3), 0);
  lv_obj_set_style_text_font(meta, &jb_mono_14, 0);
  lv_obj_set_style_text_letter_space(meta, 1, 0);
  lv_obj_set_pos(meta, 250, 272);
  meta_labels[ST_FAILED] = meta;

  screens[ST_FAILED] = scr;
}

// ---- Celebrate — SHIPPED + commit headline + checks + sha ----------------

static void build_celebrate_screen(void) {
  lv_obj_t *scr = new_screen();

  // 8 stripes layered first so info column renders on top of them.
  // Each one is 28px wide, full screen height, evenly spread.
  for (int i = 0; i < 8; i++) {
    lv_obj_t *stripe = lv_obj_create(scr);
    lv_obj_remove_style_all(stripe);
    lv_obj_set_size(stripe, 28, 480);
    lv_obj_set_pos(stripe, i * 60 + 10, 0);
    lv_obj_set_style_bg_color(stripe, lv_color_hex(CELEBRATE_STRIPE_COLORS[i]), 0);
    lv_obj_set_style_bg_opa(stripe, LV_OPA_TRANSP, 0);  // invisible until burst fires
    lv_obj_set_style_radius(stripe, 0, 0);
    lv_obj_clear_flag(stripe, LV_OBJ_FLAG_CLICKABLE);
    celebrate_stripes[i] = stripe;
  }

  badge_dots[ST_CELEBRATE] = add_state_badge(scr, "SHIP", theme::GREEN_C);
  add_time(scr);
  character_gifs[ST_CELEBRATE] = add_character_gif(scr, &clawd_celebrate_gif);

  info_kicker(scr, "SHIPPED", theme::GREEN_C, 250, 110);

  // subtitle = commit headline (e.g. "pushed to main")
  lv_obj_t *sub = info_hero(scr, "pushed to main", 250, 134, 200);
  subtitle_labels[ST_CELEBRATE] = sub;

  info_divider(scr, 250, 192, 64);

  lv_obj_t *meta = lv_label_create(scr);
  lv_label_set_text(meta, "");
  lv_obj_set_style_text_color(meta, lv_color_hex(theme::TEXT_3), 0);
  lv_obj_set_style_text_font(meta, &jb_mono_14, 0);
  lv_obj_set_style_text_letter_space(meta, 1, 0);
  lv_obj_set_pos(meta, 250, 272);
  meta_labels[ST_CELEBRATE] = meta;

  screens[ST_CELEBRATE] = scr;
}

static void build_all_screens(void) {
  build_boot_screen();
  build_sleep_screen();
  build_idle_screen();
  build_busy_screen();
  build_attention_screen();
  build_failed_screen();
  build_celebrate_screen();
}

// ---- State transitions -------------------------------------------------------------

static void apply_cached_text_to_state(DeviceState s) {
  if (subtitle_labels[s]) lv_label_set_text(subtitle_labels[s], g_subtitle);
  if (meta_labels[s])     lv_label_set_text(meta_labels[s],     g_meta);
}

static void anim_stripe_opa_cb(void *var, int32_t v) {
  lv_obj_set_style_bg_opa((lv_obj_t *)var, (lv_opa_t)v, 0);
}

// Fade each stripe in then out, staggered 40ms apart — total burst ~900ms.
// Triggered on entry into ST_CELEBRATE.
static void start_celebrate_burst(void) {
  for (int i = 0; i < 8; i++) {
    if (!celebrate_stripes[i]) continue;
    lv_obj_set_style_bg_opa(celebrate_stripes[i], LV_OPA_TRANSP, 0);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, celebrate_stripes[i]);
    lv_anim_set_exec_cb(&a, anim_stripe_opa_cb);
    lv_anim_set_values(&a, LV_OPA_TRANSP, LV_OPA_50);
    lv_anim_set_duration(&a, 450);
    lv_anim_set_playback_duration(&a, 450);
    lv_anim_set_delay(&a, i * 40);
    lv_anim_start(&a);
  }
}

// ---- Session pips (protocol v0.3.0) -------------------------------------------

// Pip color per state — falls back to neutral for unknown states.
static uint32_t pip_color_for_state(const char *state) {
  if (!state) return 0x4a4a4a;
  if (strcmp(state, "busy") == 0)      return 0xf5f5f5;  // cool white
  if (strcmp(state, "attention") == 0) return theme::AMBER_C;
  if (strcmp(state, "failed") == 0)    return theme::RED_C;
  if (strcmp(state, "celebrate") == 0) return theme::ORANGE_C;
  if (strcmp(state, "idle") == 0)      return 0x4a4a4a;
  if (strcmp(state, "sleep") == 0)     return 0x4a4a4a;
  return 0x4a4a4a;
}

// Build N pip slots + an overflow label on lv_layer_top so they overlay every
// screen (set_session_pips is independent of set_state per protocol §0.3.0).
static void build_pip_layer(void) {
  lv_obj_t *layer = lv_layer_top();
  for (int i = 0; i < MAX_PIPS; i++) {
    lv_obj_t *dot = lv_obj_create(layer);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, 6, 6);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(0x4a4a4a), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(dot, LV_OBJ_FLAG_HIDDEN);
    pip_dots[i] = dot;
  }
  pip_overflow_label = lv_label_create(layer);
  lv_label_set_text(pip_overflow_label, "");
  lv_obj_set_style_text_font(pip_overflow_label, &jb_mono_11, 0);
  lv_obj_set_style_text_color(pip_overflow_label, lv_color_hex(theme::TEXT_2), 0);
  lv_obj_add_flag(pip_overflow_label, LV_OBJ_FLAG_HIDDEN);
}

// Brief opacity flash across all visible pips when entering attention.
static void anim_pips_opa_cb(void *var, int32_t v) {
  for (int i = 0; i < MAX_PIPS; i++) {
    if (pip_dots[i] && !lv_obj_has_flag(pip_dots[i], LV_OBJ_FLAG_HIDDEN)) {
      lv_obj_set_style_bg_opa(pip_dots[i], (lv_opa_t)v, 0);
    }
  }
  (void)var;
}

static void flash_pips_attention(void) {
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, pip_dots[0]);  // arbitrary; cb iterates all
  lv_anim_set_exec_cb(&a, anim_pips_opa_cb);
  lv_anim_set_values(&a, LV_OPA_30, LV_OPA_COVER);
  lv_anim_set_duration(&a, 100);
  lv_anim_set_playback_duration(&a, 100);
  lv_anim_start(&a);
}

static void handle_set_session_pips(JsonDocument &doc, long seq) {
  JsonVariant pips_var = doc["pips"];
  if (!pips_var.is<JsonArray>()) {
    send_ack("set_session_pips", false, "missing_field", seq);
    return;
  }
  JsonArray pips = pips_var.as<JsonArray>();
  int total = (int)pips.size();

  // Right-aligned, right-to-left layout. winner is 8px filled with a 2px
  // outline; non-winner is 6px filled. Cell pitch 14px keeps the row tight.
  constexpr int RIGHT_X = 480 - 28;  // right margin
  constexpr int CENTER_Y = 22;
  constexpr int CELL_PITCH = 14;

  // Hide the overflow label by default; we re-show only when needed.
  if (pip_overflow_label) lv_obj_add_flag(pip_overflow_label, LV_OBJ_FLAG_HIDDEN);

  // How many slots get drawn as actual pips:
  //   total <= MAX_PIPS  → all pips drawn, no overflow text
  //   total >  MAX_PIPS  → first 5 pips drawn, slot 6 becomes "<N-5>+" text
  bool overflow = (total > MAX_PIPS);
  int n_drawn = overflow ? (MAX_PIPS - 1) : total;
  if (n_drawn > MAX_PIPS) n_drawn = MAX_PIPS;

  bool any_attention_now = false;

  for (int i = 0; i < n_drawn; i++) {
    JsonObject pip = pips[i].as<JsonObject>();
    const char *state = pip["state"];
    bool winner = pip["winner"] | false;

    if (state && strcmp(state, "attention") == 0) any_attention_now = true;

    lv_obj_t *dot = pip_dots[i];
    if (!dot) continue;
    int size = winner ? 8 : 6;
    lv_obj_set_size(dot, size, size);
    lv_obj_set_style_bg_color(dot, lv_color_hex(pip_color_for_state(state)), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    if (winner) {
      lv_obj_set_style_outline_width(dot, 2, 0);
      lv_obj_set_style_outline_color(dot, lv_color_hex(theme::INK), 0);
      lv_obj_set_style_outline_opa(dot, LV_OPA_COVER, 0);
    } else {
      lv_obj_set_style_outline_width(dot, 0, 0);
    }
    int cx = RIGHT_X - i * CELL_PITCH;
    lv_obj_set_pos(dot, cx - size / 2, CENTER_Y - size / 2);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_HIDDEN);
  }

  // Hide unused pip slots.
  for (int i = n_drawn; i < MAX_PIPS; i++) {
    if (pip_dots[i]) lv_obj_add_flag(pip_dots[i], LV_OBJ_FLAG_HIDDEN);
  }

  // Render overflow label at the leftmost slot if needed.
  if (overflow && pip_overflow_label) {
    char buf[8];
    snprintf(buf, sizeof(buf), "%d+", total - n_drawn);
    lv_label_set_text(pip_overflow_label, buf);
    int cx = RIGHT_X - n_drawn * CELL_PITCH;
    lv_obj_set_pos(pip_overflow_label, cx - 14, CENTER_Y - 7);
    lv_obj_clear_flag(pip_overflow_label, LV_OBJ_FLAG_HIDDEN);
  }

  // Flash once if a new attention pip just appeared.
  if (any_attention_now && !pip_any_attention_prev) {
    flash_pips_attention();
  }
  pip_any_attention_prev = any_attention_now;

  send_ack("set_session_pips", true, nullptr, seq);
}

// ---- Phase D animations -------------------------------------------------------

// Border opacity setter for attention's slow breath.
static void anim_border_opa_cb(void *var, int32_t v) {
  lv_obj_set_style_border_opa((lv_obj_t *)var, (lv_opa_t)v, 0);
}

// Dot opacity setter for idle/busy badge breath.
static void anim_dot_opa_cb(void *var, int32_t v) {
  lv_obj_set_style_bg_opa((lv_obj_t *)var, (lv_opa_t)v, 0);
}

// 0.5Hz attention border pulse: 15% ↔ 100% opacity, 1s each direction = 2s cycle.
// Per design_v2 rationale: pulse means "decision pending", color means urgency.
// Dramatic range so the breath is unmistakable on the cream bg.
static void start_attention_breathing(void) {
  if (!attention_border) return;
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, attention_border);
  lv_anim_set_exec_cb(&a, anim_border_opa_cb);
  lv_anim_set_values(&a, LV_OPA_20, LV_OPA_COVER);
  lv_anim_set_duration(&a, 1000);
  lv_anim_set_playback_duration(&a, 1000);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
  lv_anim_start(&a);
}

// 2s breath on idle / busy badge dot — system "heartbeat" cue.
// Wider opacity range so the 8px dot breath is visible at glance distance.
static void start_dot_breathing(DeviceState s) {
  if (!badge_dots[s]) return;
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, badge_dots[s]);
  lv_anim_set_exec_cb(&a, anim_dot_opa_cb);
  lv_anim_set_values(&a, LV_OPA_20, LV_OPA_COVER);  // ~80% range — visible at 8px size
  lv_anim_set_duration(&a, 1000);
  lv_anim_set_playback_duration(&a, 1000);
  lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
  lv_anim_start(&a);
}

// Damped horizontal shake for failed entry. exec_cb computes the offset from the
// animation value (0..320 mapped to time 0..320ms) using sine × exponential decay.
// Amplitude bumped to 24px so the "ugh" impact is clear at glance distance.
static void shake_x_cb(void *var, int32_t v) {
  // v: 0..320 (linear time in ms). t in [0,1].
  float t = (float)v * (1.0f / 320.0f);
  // Damped sine: 4 cycles, decay so amplitude tapers from ~24px to near zero.
  float amp = 24.0f * sinf(2.0f * 3.14159f * 4.0f * t) * expf(-4.0f * t);
  lv_obj_set_style_translate_x((lv_obj_t *)var, (int32_t)amp, 0);
}

// LVGL pins screen objects to the display's (0,0) — translating them does
// nothing visible. Shake the failed screen's character GIF instead; that's
// the dominant visual element and reading the shake on it is unambiguous.
static void start_failed_shake(void) {
  lv_obj_t *target = character_gifs[ST_FAILED];
  if (!target) return;
  lv_obj_set_style_translate_x(target, 0, 0);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, target);
  lv_anim_set_exec_cb(&a, shake_x_cb);
  lv_anim_set_values(&a, 0, 320);
  lv_anim_set_duration(&a, 320);
  lv_anim_start(&a);
}

static void transition_to(DeviceState s) {
  if (s < 0 || s >= ST_COUNT || !screens[s]) return;

  // Auto-reset cross-state leakage (per Agent A sync).
  // When state changes, clear cached subtitle / meta and any per-state widgets
  // so the new state starts fresh. Mac (or demo mode) repopulates after.
  // Skip on identity transitions (e.g. set_state idle while already idle —
  // we don't want to wipe legitimate ongoing content).
  if (current_state != s) {
    g_subtitle[0] = '\0';
    g_meta[0] = '\0';
    if (busy_arc)        lv_bar_set_value(busy_arc, 0, LV_ANIM_OFF);
    if (busy_pct_label)  lv_label_set_text(busy_pct_label, "");
    // NOTE: do NOT clear current_prompt_id / attn_tool_label / attn_cmd_label /
    // attn_desc_label here. Mac may send show_prompt BEFORE set_state attention
    // (prepare first, surface second). Clearing on transition loses that data
    // and the ALLOW/DENY click would either fire with empty id or render an
    // empty attention screen. show_prompt is the single writer; new prompts
    // overwrite the old. Stale-but-safe across non-attention transitions.
    demo_busy_progress = 0;
  }

  current_state = s;
  state_entered_ms = millis();
  apply_cached_text_to_state(s);
  // 300ms fade between screens — matches design_v2 motion token "medium".
  lv_screen_load_anim(screens[s], LV_SCR_LOAD_ANIM_FADE_IN, 300, 0, false);
  if (s == ST_CELEBRATE) start_celebrate_burst();
  if (s == ST_FAILED)    start_failed_shake();
}

// Per Agent A sync + protocol §3.1: active states fall back to idle after 30s
// of no Mac commands. Sleep stays sleep (intentional). Idle stays idle.
// celebrate already auto-returns in 1.5s.
static constexpr unsigned long MAC_OFFLINE_TIMEOUT_MS = 30000;

// Demo mode auto-cycle sequence — covers all 6 visual states for video / showcase.
static const DeviceState DEMO_SEQUENCE[] = {
  ST_SLEEP, ST_IDLE, ST_BUSY, ST_ATTENTION, ST_FAILED, ST_CELEBRATE,
};
static constexpr size_t DEMO_LEN = sizeof(DEMO_SEQUENCE) / sizeof(DEMO_SEQUENCE[0]);

static void demo_set_text(const char *subtitle, const char *meta) {
  size_t n = strlen(subtitle); if (n > TEXT_MAX_LEN) n = TEXT_MAX_LEN;
  memcpy(g_subtitle, subtitle, n); g_subtitle[n] = '\0';
  n = strlen(meta); if (n > TEXT_MAX_LEN) n = TEXT_MAX_LEN;
  memcpy(g_meta, meta, n); g_meta[n] = '\0';
  apply_cached_text_to_state(current_state);
}

// Move to the next state in DEMO_SEQUENCE and seed it with representative
// fake data so the demo screen looks like a real working session.
static void demo_advance(void) {
  size_t idx = 0;
  for (size_t i = 0; i < DEMO_LEN; i++) {
    if (DEMO_SEQUENCE[i] == current_state) { idx = (i + 1) % DEMO_LEN; break; }
  }
  DeviceState target = DEMO_SEQUENCE[idx];
  transition_to(target);

  switch (target) {
    case ST_SLEEP:
      demo_set_text("", "");
      break;
    case ST_IDLE:
      demo_set_text("awake, no task", "15:42  next: standup in 8m");
      break;
    case ST_BUSY:
      demo_busy_progress = 0;
      if (busy_arc) lv_bar_set_value(busy_arc, 0, LV_ANIM_OFF);
      if (busy_pct_label) lv_label_set_text(busy_pct_label, "0%");
      demo_set_text("Refactoring auth module...", "3.2k tokens  ·  12s");
      break;
    case ST_ATTENTION:
      strncpy(current_prompt_id, "demo_prompt", PROMPT_ID_MAX - 1);
      current_prompt_id[PROMPT_ID_MAX - 1] = '\0';
      if (attn_tool_label) lv_label_set_text(attn_tool_label, "Bash");
      if (attn_cmd_label)  lv_label_set_text(attn_cmd_label,  "rm -rf node_modules");
      break;
    case ST_FAILED:
      demo_set_text("Test suite broke", "3 of 142 tests failing  ·  exit 1");
      break;
    case ST_CELEBRATE:
      demo_set_text("Pushed to main", "build green  ·  ship it");
      break;
    default: break;
  }
  demo_last_advance_ms = millis();
}

static void demo_toggle(void) {
  demo_mode = !demo_mode;
  if (demo_mode) {
    // Force start at sleep regardless of current state for predictable opening.
    current_state = ST_CELEBRATE;  // so demo_advance picks ST_SLEEP next
    demo_advance();
  } else {
    transition_to(ST_IDLE);
    demo_set_text("", "");
  }
}

// While demo mode is active, also tick the busy progress arc so the screen
// looks alive instead of a static 0%.
static void demo_tick_busy_progress(void) {
  if (!demo_mode || current_state != ST_BUSY) return;
  unsigned long elapsed = millis() - demo_last_advance_ms;
  int pct = (int)((elapsed * 100) / DEMO_DWELL_MS);
  if (pct > 100) pct = 100;
  if (pct != demo_busy_progress) {
    demo_busy_progress = pct;
    if (busy_arc) lv_bar_set_value(busy_arc, pct, LV_ANIM_OFF);
    if (busy_pct_label) {
      char buf[8];
      snprintf(buf, sizeof(buf), "%d%%", pct);
      lv_label_set_text(busy_pct_label, buf);
    }
  }
}

static void poll_state_timers(void) {
  unsigned long now = millis();

  // celebrate self-exit after 1.5s — applies even in demo mode (advance loop
  // will move on to sleep; the 1.5s celebrate window is the visual feature).
  if (current_state == ST_CELEBRATE && !demo_mode
      && now - state_entered_ms >= 1500) {
    transition_to(ST_IDLE);
    return;
  }

  if (demo_mode) {
    demo_tick_busy_progress();
    if (now - demo_last_advance_ms >= DEMO_DWELL_MS) {
      demo_advance();
    }
    return;  // 30s timeout doesn't apply in demo mode
  }

  bool active = (current_state == ST_BUSY
              || current_state == ST_ATTENTION
              || current_state == ST_FAILED);
  if (active && last_cmd_ms != 0 && now - last_cmd_ms > MAC_OFFLINE_TIMEOUT_MS) {
    transition_to(ST_IDLE);
  }
}

// ---- Button handlers (attention) ---------------------------------------------------

// Always emit evt:approval on button click — even if current_prompt_id is empty.
// The Mac side filters by id; sending with empty id is preferable to silent
// drop because it surfaces the click event regardless of any race with
// show_prompt timing.
static void btn_yes_cb(lv_event_t *e) {
  touch_consumed_by_button = true;
  send_evt_approval(current_prompt_id, "yes");
}

static void btn_no_cb(lv_event_t *e) {
  touch_consumed_by_button = true;
  send_evt_approval(current_prompt_id, "no");
}

// ---- Command handlers --------------------------------------------------------------

static void handle_ping(JsonDocument &doc, long seq) {
  send_ack("ping", true, nullptr, seq);
}

static void handle_set_text(JsonDocument &doc, long seq) {
  const char *id = doc["id"];
  const char *text = doc["text"];
  if (!id || !text) {
    send_ack("set_text", false, "missing_field", seq);
    return;
  }
  char *target = nullptr;
  if (strcmp(id, "subtitle") == 0)   target = g_subtitle;
  else if (strcmp(id, "meta") == 0)  target = g_meta;
  if (!target) {
    send_ack("set_text", false, "unknown_text_id", seq);
    return;
  }
  size_t n = strlen(text);
  if (n > TEXT_MAX_LEN) n = TEXT_MAX_LEN;
  memcpy(target, text, n);
  target[n] = '\0';
  // Update active screen's label (other screens get updated on transition).
  apply_cached_text_to_state(current_state);
  send_ack("set_text", true, nullptr, seq);
}

static void handle_set_state(JsonDocument &doc, long seq) {
  if (doc["state"].isNull()) {
    send_ack("set_state", false, "missing_field", seq);
    return;
  }
  const char *state = doc["state"];
  if (!state) {
    send_ack("set_state", false, "missing_field", seq);
    return;
  }
  DeviceState target;
  if      (strcmp(state, "sleep") == 0)     target = ST_SLEEP;
  else if (strcmp(state, "idle") == 0)      target = ST_IDLE;
  else if (strcmp(state, "busy") == 0)      target = ST_BUSY;
  else if (strcmp(state, "attention") == 0) target = ST_ATTENTION;
  else if (strcmp(state, "failed") == 0)    target = ST_FAILED;
  else if (strcmp(state, "celebrate") == 0) target = ST_CELEBRATE;
  else {
    send_ack("set_state", false, "unknown_state", seq);
    return;
  }
  transition_to(target);
  send_ack("set_state", true, nullptr, seq);
}

static void handle_set_progress(JsonDocument &doc, long seq) {
  if (doc["pct"].isNull()) {
    send_ack("set_progress", false, "missing_field", seq);
    return;
  }
  if (!doc["pct"].is<int>() && !doc["pct"].is<float>()) {
    send_ack("set_progress", false, "invalid_value", seq);
    return;
  }
  int pct = doc["pct"].as<int>();
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  if (busy_arc) lv_bar_set_value(busy_arc, pct, LV_ANIM_OFF);
  if (busy_pct_label) {
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", pct);
    lv_label_set_text(busy_pct_label, buf);
  }
  send_ack("set_progress", true, nullptr, seq);
}

static void handle_show_prompt(JsonDocument &doc, long seq) {
  const char *id = doc["id"];
  const char *tool = doc["tool"];
  const char *command = doc["command"];
  if (!id || !tool || !command) {
    send_ack("show_prompt", false, "missing_field", seq);
    return;
  }
  // Save id for evt:approval.
  size_t n = strlen(id);
  if (n >= PROMPT_ID_MAX) n = PROMPT_ID_MAX - 1;
  memcpy(current_prompt_id, id, n);
  current_prompt_id[n] = '\0';

  if (attn_tool_label) lv_label_set_text(attn_tool_label, tool);
  if (attn_cmd_label)  lv_label_set_text(attn_cmd_label, command);

  // Optional desc — session context (e.g. originating prompt).
  // Truncate at 80 bytes to keep the layout stable.
  if (attn_desc_label) {
    const char *desc = doc["desc"];
    if (desc) {
      size_t dn = strlen(desc);
      if (dn > 80) dn = 80;
      char buf[81];
      memcpy(buf, desc, dn);
      buf[dn] = '\0';
      lv_label_set_text(attn_desc_label, buf);
    } else {
      lv_label_set_text(attn_desc_label, "");
    }
  }
  send_ack("show_prompt", true, nullptr, seq);
}

static void handle_set_brightness(JsonDocument &doc, long seq) {
  if (doc["value"].isNull()) {
    send_ack("set_brightness", false, "missing_field", seq);
    return;
  }
  if (!doc["value"].is<int>() && !doc["value"].is<float>()) {
    send_ack("set_brightness", false, "invalid_value", seq);
    return;
  }
  int v = doc["value"].as<int>();
  if (v < 0) v = 0;
  if (v > 100) v = 100;
  current_brightness = v;
  // Crude binary backlight via expander. Real PWM lives in Step 6.
  expander->digitalWrite(5, v > 0 ? HIGH : LOW);
  send_ack("set_brightness", true, nullptr, seq);
}

static void handle_command(JsonDocument &doc) {
  const char *cmd = doc["cmd"];
  long seq = doc["seq"] | -1L;
  if (!cmd) {
    send_ack("", false, "missing_field", seq);
    return;
  }
  // Mac always wins: any command exits demo mode (Mac is now driving).
  if (demo_mode) demo_mode = false;
  if      (strcmp(cmd, "ping") == 0)              handle_ping(doc, seq);
  else if (strcmp(cmd, "set_text") == 0)          handle_set_text(doc, seq);
  else if (strcmp(cmd, "set_state") == 0)         handle_set_state(doc, seq);
  else if (strcmp(cmd, "set_progress") == 0)      handle_set_progress(doc, seq);
  else if (strcmp(cmd, "show_prompt") == 0)       handle_show_prompt(doc, seq);
  else if (strcmp(cmd, "set_brightness") == 0)    handle_set_brightness(doc, seq);
  else if (strcmp(cmd, "set_session_pips") == 0)  handle_set_session_pips(doc, seq);
  else                                            send_ack(cmd, false, "unknown_cmd", seq);
}

// ---- Session / serial polling ------------------------------------------------------

static void send_ready_tracked(void) {
  send_ready();
  last_ready_ms = millis();
}

static constexpr unsigned long SESSION_IDLE_MS = 800;
static constexpr unsigned long READY_DEDUP_MS = 500;

static void maybe_greet_new_session(void) {
  unsigned long now = millis();
  bool likely_new_session = (last_cmd_ms == 0) || (now - last_cmd_ms > SESSION_IDLE_MS);
  bool ready_stale = (now - last_ready_ms > READY_DEDUP_MS);
  if (likely_new_session && ready_stale) {
    send_ready_tracked();
  }
}

static void poll_host_attach(void) {
  static bool was_connected = false;
  bool now = (bool)Serial;
  if (now && !was_connected) {
    send_ready_tracked();
  }
  was_connected = now;
}

static void poll_serial(void) {
  static char line_buf[LINE_BUF_MAX + 1];
  static uint16_t line_len = 0;
  static bool overflowed = false;

  while (Serial.available() > 0) {
    int c = Serial.read();
    if (c < 0) break;
    if (c == '\n') {
      if (overflowed) {
        send_ack("", false, "parse_error", -1);
      } else if (line_len > 0) {
        maybe_greet_new_session();
        line_buf[line_len] = '\0';
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, line_buf, line_len);
        if (err) {
          send_ack("", false, "parse_error", -1);
        } else {
          handle_command(doc);
        }
        last_cmd_ms = millis();
      }
      line_len = 0;
      overflowed = false;
    } else if (c == '\r') {
      // ignore
    } else if (line_len < LINE_BUF_MAX) {
      line_buf[line_len++] = (char)c;
    } else {
      overflowed = true;
    }
  }
}

// Emit evt:tap for non-button releases.
// Buttons set touch_consumed_by_button via their click handlers; otherwise we treat
// the release as a generic tap.
// Also detects the demo-mode gesture: a >2s long-press starting in the top-left
// 60×60 corner toggles device-driven state cycling (no Mac required).
static void poll_tap_events(void) {
  if (!tap_pending) return;

  bool is_demo_gesture = (last_press_duration_ms >= DEMO_LONG_PRESS_MS)
                      && (press_x >= 0 && press_x < DEMO_CORNER_SIZE)
                      && (press_y >= 0 && press_y < DEMO_CORNER_SIZE);
  if (is_demo_gesture) {
    demo_toggle();
  } else if (!touch_consumed_by_button) {
    send_evt_tap(tap_x, tap_y);
  }
  tap_pending = false;
  touch_consumed_by_button = false;
}

// ---- setup / loop ------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  delay(100);

  Wire.begin(47, 48);
  expander->pinMode(5, OUTPUT);
  expander->pinMode(6, OUTPUT);
  expander->digitalWrite(6, LOW);
  delay(200);
  expander->digitalWrite(5, LOW);
  delay(200);
  expander->digitalWrite(5, HIGH);
  delay(200);

  gfx->begin();
  gfx->fillScreen(BLACK);

  GT911.setPins(-1, -1);
  GT911.begin(Wire, GT911_SLAVE_ADDRESS_L, 47, 48);
  GT911.setMaxTouchPoint(1);

  lv_init();
  lv_tick_set_cb(millis_cb);

  screenWidth = gfx->width();
  screenHeight = gfx->height();

#ifdef DIRECT_RENDER_MODE
  bufSize = screenWidth * screenHeight;
  disp_draw_buf = (lv_color_t *)gfx->getFramebuffer();
#else
  bufSize = screenWidth * 50;
  disp_draw_buf = (lv_color_t *)heap_caps_malloc(bufSize * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!disp_draw_buf) {
    disp_draw_buf = (lv_color_t *)heap_caps_malloc(bufSize * 2, MALLOC_CAP_8BIT);
  }
#endif

  if (!disp_draw_buf) return;

  disp = lv_display_create(screenWidth, screenHeight);
  lv_display_set_flush_cb(disp, my_disp_flush);
#ifdef DIRECT_RENDER_MODE
  lv_display_set_buffers(disp, disp_draw_buf, NULL, bufSize * 2, LV_DISPLAY_RENDER_MODE_DIRECT);
#else
  lv_display_set_buffers(disp, disp_draw_buf, NULL, bufSize * 2, LV_DISPLAY_RENDER_MODE_PARTIAL);
#endif

  lv_indev_t *indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, my_touchpad_read);
  lv_display_add_event_cb(disp, rounder_event_cb, LV_EVENT_INVALIDATE_AREA, NULL);

  build_all_screens();
  build_pip_layer();
  // Persistent looping animations — fire once, run forever (LVGL keeps them
  // alive even when their target screen is hidden).
  start_attention_breathing();
  start_dot_breathing(ST_IDLE);
  start_dot_breathing(ST_BUSY);
  transition_to(ST_BOOT);
}

void loop() {
  poll_host_attach();
  poll_serial();
  lv_task_handler();
  poll_tap_events();
  poll_state_timers();

#ifdef DIRECT_RENDER_MODE
  gfx->draw16bitRGBBitmap(0, 0, (uint16_t *)disp_draw_buf, screenWidth, screenHeight);
#endif

  delay(5);
}
