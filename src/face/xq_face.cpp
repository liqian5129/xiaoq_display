// Ported from buddy_emoji_handoff/lvgl/xiaoq_emotions.c, adapted to LVGL 9.3.
// Implements the 5 TODOs from the handoff: 600ms crossfade, blink timer, float
// animation, Z-glyph labels (sleep), heart composite (love), comfort arms.
#include "xq_face.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

#define HEX_CYAN    0x7DF0FF
#define HEX_WARM    0xFFD28A
#define HEX_PINK    0xFF9BB8
#define HEX_PEACH   0xFFB088
#define HEX_MINT    0x88FFC6
#define HEX_LILAC   0xC5A3FF
#define HEX_WHITE   0xFFFFFF

const uint32_t XQ_BG_SOLID_HEX[4] = {
    0x0A2438,   // COOL
    0x2F1A26,   // WARM
    0x1F1A38,   // PLAYFUL
    0x060D1C,   // SLEEP
};
const uint32_t XQ_BG_DARK_HEX = 0x141414;

const char* const XQ_FACE_NAMES[XQ_EMOTION_COUNT] = {
    "neutral", "focus", "idle_watch", "sleep",
    "content", "warm_smile", "listen", "comfort",
    "wink", "smirk", "side_eye", "peek",
    "surprised", "blush", "sleepy", "love",
};

bool xq_face_from_name(const char* name, xq_emotion_t* out) {
    if (!name || !out) return false;
    for (int i = 0; i < XQ_EMOTION_COUNT; i++) {
        if (strcmp(name, XQ_FACE_NAMES[i]) == 0) {
            *out = (xq_emotion_t)i;
            return true;
        }
    }
    return false;
}

xq_emotion_def_t XQ_EMOTIONS[XQ_EMOTION_COUNT] = {
    /* 0 NEUTRAL */    { "neutral", XQ_FAMILY_COOL, {0}, HEX_CYAN,
                         { XQ_SHAPE_BAR,      165, 230, 116, 16, 0 },
                         { XQ_SHAPE_BAR,      315, 230, 116, 16, 0 },
                         0, {{}} },
    /* 1 FOCUS */      { "focus", XQ_FAMILY_COOL, {0}, HEX_CYAN,
                         { XQ_SHAPE_BAR_TILT, 165, 230, 100, 10, -4 },
                         { XQ_SHAPE_BAR_TILT, 315, 230, 100, 10, +4 },
                         0, {{}} },
    /* 2 IDLE_WATCH */ { "idle_watch", XQ_FAMILY_COOL, {0}, HEX_CYAN,
                         { XQ_SHAPE_BAR,      183, 230, 90, 16, 0 },
                         { XQ_SHAPE_BAR,      333, 230, 90, 16, 0 },
                         0, {{}} },
    /* 3 SLEEP */      { "sleep", XQ_FAMILY_SLEEP, {0}, HEX_CYAN,
                         { XQ_SHAPE_BAR,      165, 230, 120, 3, 0 },
                         { XQ_SHAPE_BAR,      315, 230, 120, 3, 0 },
                         3, {
                           { XQ_ACC_Z, 370, 150, 0, 0, 255, 38 },
                           { XQ_ACC_Z, 395, 105, 0, 0, 178, 28 },
                           { XQ_ACC_Z, 415,  75, 0, 0, 115, 22 },
                         } },
    /* 4 CONTENT */    { "content", XQ_FAMILY_WARM, {0}, HEX_WARM,
                         { XQ_SHAPE_ARC_UP,   165, 230, 110, 14, 0 },
                         { XQ_SHAPE_ARC_UP,   315, 230, 110, 14, 0 },
                         0, {{}} },
    /* 5 WARM_SMILE */ { "warm_smile", XQ_FAMILY_WARM, {0}, HEX_PINK,
                         { XQ_SHAPE_ARC_UP,   165, 230, 116, 22, 0 },
                         { XQ_SHAPE_ARC_UP,   315, 230, 116, 22, 0 },
                         2, {
                           { XQ_ACC_BLUSH, 155, 280, 34, 14, 46, 0 },
                           { XQ_ACC_BLUSH, 325, 280, 34, 14, 46, 0 },
                         } },
    /* 6 LISTEN */     { "listen", XQ_FAMILY_WARM, {0}, HEX_WARM,
                         { XQ_SHAPE_BAR,      165, 230, 60, 14, 0 },
                         { XQ_SHAPE_BAR,      315, 230, 60, 14, 0 },
                         2, {
                           { XQ_ACC_RING, 165, 230, 100, 100, 255, 2 },
                           { XQ_ACC_RING, 315, 230, 100, 100, 255, 2 },
                         } },
    /* 7 COMFORT */    { "comfort", XQ_FAMILY_WARM, {0}, HEX_PEACH,
                         { XQ_SHAPE_ARC_UP,   165, 230, 96, 18, 0 },
                         { XQ_SHAPE_ARC_UP,   315, 230, 96, 18, 0 },
                         2, {
                           { XQ_ACC_ARM,  70, 320, 180, 310, 140, 6 },
                           { XQ_ACC_ARM, 410, 320, 300, 310, 140, 6 },
                         } },
    /* 8 WINK */       { "wink", XQ_FAMILY_PLAYFUL, {0}, HEX_MINT,
                         { XQ_SHAPE_BAR,      165, 230, 116, 16, 0 },
                         { XQ_SHAPE_ARC_UP,   315, 230, 100, 14, 0 },
                         0, {{}} },
    /* 9 SMIRK */      { "smirk", XQ_FAMILY_PLAYFUL, {0}, HEX_LILAC,
                         { XQ_SHAPE_BAR_TILT, 165, 224, 110, 14, -10 },
                         { XQ_SHAPE_BAR_TILT, 315, 234, 110, 14, -8 },
                         0, {{}} },
    /* 10 SIDE_EYE */  { "side_eye", XQ_FAMILY_PLAYFUL, {0}, HEX_LILAC,
                         { XQ_SHAPE_BAR,      187, 230, 70, 16, 0 },
                         { XQ_SHAPE_BAR,      337, 230, 70, 16, 0 },
                         0, {{}} },
    /* 11 PEEK */      { "peek", XQ_FAMILY_PLAYFUL, {0}, HEX_MINT,
                         { XQ_SHAPE_BAR,      165, 230, 116, 16, 0 },
                         { XQ_SHAPE_BAR,      315, 230, 100,  5, 0 },
                         0, {{}} },
    /* 12 SURPRISED */ { "surprised", XQ_FAMILY_COOL, {0}, HEX_CYAN,
                         { XQ_SHAPE_CIRCLE,   165, 230, 56, 56, 0 },
                         { XQ_SHAPE_CIRCLE,   315, 230, 56, 56, 0 },
                         0, {{}} },
    /* 13 BLUSH */     { "blush", XQ_FAMILY_WARM, {0}, HEX_PINK,
                         { XQ_SHAPE_ARC_DN,   165, 240, 100, 14, 0 },
                         { XQ_SHAPE_ARC_DN,   315, 240, 100, 14, 0 },
                         2, {
                           { XQ_ACC_BLUSH, 155, 285, 42, 18, 82, 0 },
                           { XQ_ACC_BLUSH, 325, 285, 42, 18, 82, 0 },
                         } },
    /* 14 SLEEPY */    { "sleepy", XQ_FAMILY_SLEEP, {0}, HEX_CYAN,
                         { XQ_SHAPE_BAR,      165, 242, 116, 8, 0 },
                         { XQ_SHAPE_BAR,      315, 242, 116, 8, 0 },
                         2, {
                           { XQ_ACC_EYELID, 165, 220, 116, 18, 38, 0 },
                           { XQ_ACC_EYELID, 315, 220, 116, 18, 38, 0 },
                         } },
    /* 15 LOVE */      { "love", XQ_FAMILY_WARM, {0}, HEX_PINK,
                         { XQ_SHAPE_HEART,    165, 230, 60, 60, 0 },
                         { XQ_SHAPE_HEART,    315, 230, 60, 60, 0 },
                         0, {{}} },
};

struct xq_face_s {
    lv_obj_t* root;
    lv_obj_t* stage;
    lv_obj_t* eye_left;          // rect-style eye (BAR / BAR_TILT / CIRCLE)
    lv_obj_t* eye_right;
    lv_obj_t* eye_left_arc;      // arc-style eye (ARC_UP / ARC_DN), lv_arc widget
    lv_obj_t* eye_right_arc;
    lv_obj_t* acc[XQ_MAX_ACC];
    // Sleep Z labels (3 sizes per spec).
    lv_obj_t* z_labels[3];
    // Love heart composites (2 circles + 1 rotated square each).
    lv_obj_t* heart_l;
    lv_obj_t* heart_r;
    // Comfort arm arcs (lv_arc widgets, render bezier-like curves).
    lv_obj_t* arm_arcs[2];
    xq_emotion_t current;
    xq_emotion_t pending;
    uint16_t xfade_dur_ms;      // total duration for current crossfade (split fade-out/fade-in)
    xq_theme_t theme;
    bool blink_on;
    bool float_on;
    bool blink_active;          // currently in eye-shut state
    bool xfade_active;          // currently in 600ms crossfade
    lv_timer_t* blink_timer;
    lv_anim_t   float_anim;     // tracked for cleanup (LVGL will dedupe by var)
};

static lv_color_t hex2c(uint32_t h) { return lv_color_hex(h); }

static uint32_t xq_bg_for(const xq_face_t* f, xq_family_t fam) {
    if (f->theme == XQ_THEME_DARK || f->theme == XQ_THEME_MONO) return XQ_BG_DARK_HEX;
    return XQ_BG_SOLID_HEX[fam];
}
static uint32_t xq_eye_color_for(const xq_face_t* f, const xq_emotion_def_t* e) {
    if (f->theme == XQ_THEME_MONO) return HEX_WHITE;
    return e->eye_color_hex;
}

// Apply geometry + style of one xq_eye_t to an lv_obj rect.
static void apply_shape(lv_obj_t* obj, const xq_eye_t* e, uint32_t color_hex) {
    int16_t w = e->w, h = e->h;
    int16_t x = e->x - w/2;
    int16_t y = e->y - h/2;
    lv_obj_set_pos(obj, x, y);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_bg_color(obj, hex2c(color_hex), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(obj, 0, 0);

    switch (e->kind) {
        case XQ_SHAPE_BAR:
            lv_obj_set_style_radius(obj, h/2, 0);
            lv_obj_set_style_transform_rotation(obj, 0, 0);
            break;
        case XQ_SHAPE_BAR_TILT:
            lv_obj_set_style_radius(obj, h/2, 0);
            lv_obj_set_style_transform_rotation(obj, e->rot_deg * 10, 0);
            break;
        case XQ_SHAPE_CIRCLE:
            lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
            lv_obj_set_style_transform_rotation(obj, 0, 0);
            break;
        case XQ_SHAPE_ARC_UP:
        case XQ_SHAPE_ARC_DN:
            // Should never reach here — apply_eye routes ARC_UP/DN to the
            // separate lv_arc widget. Hide the rect so a stale BAR doesn't
            // sit underneath the arc.
            lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
            break;
        case XQ_SHAPE_HEART:
            // Eye obj is hidden — heart_l/heart_r composites take over.
            lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
            lv_obj_set_style_radius(obj, 0, 0);
            break;
    }

#if XQ_USE_SHADOW_GLOW
    if (e->kind != XQ_SHAPE_HEART) {
        lv_obj_set_style_shadow_color(obj, hex2c(color_hex), 0);
        lv_obj_set_style_shadow_width(obj, 40, 0);
        lv_obj_set_style_shadow_spread(obj, 8, 0);
        lv_obj_set_style_shadow_opa(obj, LV_OPA_60, 0);
    } else {
        lv_obj_set_style_shadow_opa(obj, LV_OPA_TRANSP, 0);
    }
#endif
}

// Render an arm (comfort emotion) as a thin rotated rounded bar from start
// (a->x, a->y) to end (a->w, a->h). Bezier curve simplification — a straight
// stroke reads "arm" well enough at this scale.
static void apply_arm(lv_obj_t* obj, const xq_acc_t* a, uint32_t color_hex) {
    float dx = (float)(a->w - a->x);
    float dy = (float)(a->h - a->y);
    float length = sqrtf(dx*dx + dy*dy);
    float angle_rad = atan2f(dy, dx);
    int16_t stroke = a->extra > 0 ? a->extra : 6;
    int16_t cx = (a->x + a->w) / 2;
    int16_t cy = (a->y + a->h) / 2;
    int16_t len_i = (int16_t)length;

    lv_obj_set_pos(obj, cx - len_i/2, cy - stroke/2);
    lv_obj_set_size(obj, len_i, stroke);
    lv_obj_set_style_radius(obj, stroke/2, 0);
    lv_obj_set_style_bg_color(obj, hex2c(color_hex), 0);
    lv_obj_set_style_bg_opa(obj, a->opa, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    int16_t deg = (int16_t)(angle_rad * 180.0f / 3.14159265f);
    lv_obj_set_style_transform_rotation(obj, deg * 10, 0);
    lv_obj_set_style_shadow_opa(obj, LV_OPA_TRANSP, 0);
}

static void apply_accessory(lv_obj_t* obj, const xq_acc_t* a, uint32_t eye_color_hex) {
    if (a->kind == XQ_ACC_ARM) {
        apply_arm(obj, a, eye_color_hex);
        return;
    }
    lv_obj_set_pos(obj, a->x - a->w/2, a->y - a->h/2);
    lv_obj_set_size(obj, a->w ? a->w : 1, a->h ? a->h : 1);
    lv_obj_set_style_bg_color(obj, hex2c(eye_color_hex), 0);
    lv_obj_set_style_bg_opa(obj, a->opa, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_transform_rotation(obj, 0, 0);
    lv_obj_set_style_shadow_opa(obj, LV_OPA_TRANSP, 0);

    switch (a->kind) {
        case XQ_ACC_BLUSH:
        case XQ_ACC_EYELID:
            lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
            break;
        case XQ_ACC_RING:
            lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
            lv_obj_set_style_border_color(obj, hex2c(eye_color_hex), 0);
            lv_obj_set_style_border_width(obj, a->extra, 0);
            lv_obj_set_style_border_opa(obj, a->opa, 0);
            lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
            break;
        default: break;  // ARM handled above; Z handled by z_labels
    }
}

// ---- arc-shape eye (lv_arc) ------------------------------------------------
// Shallow shaved-arc shape per design (content/warm_smile/comfort/blush).
// Span 60° (30° each side of apex) — much flatter than a 100° wedge so the
// arc reads as a thin curve, not a fat semicircle wedge.
//   chord    = 2R · sin(30°) = R          → R = w
//   sagitta  = R · (1 - cos(30°)) = 0.134R
//   chord-to-widget-center = R · cos(30°) = 0.866R
// Stroke = h/2 — spec h is bbox height in BAR shape; for ARC the actual
// drawn stroke needs to be much thinner to match the design previews.
static void apply_arc_shape(lv_obj_t* arc, const xq_eye_t* e, uint32_t color_hex) {
    int16_t w = e->w;
    if (w < 20) w = 20;
    int16_t thickness = e->h / 2;
    if (thickness < 4) thickness = 4;
    int16_t R = w;                                   // chord = R for span 60°
    int16_t widget_size = R * 2 + thickness * 2;
    int16_t chord_to_center = (R * 866) / 1000;      // R · cos(30°)

    int32_t start_angle, end_angle;
    int16_t cy;
    if (e->kind == XQ_SHAPE_ARC_UP) {
        // ︵ — apex at 270° (top), 60° span centered there.
        start_angle = 240;
        end_angle   = 300;
        cy = e->y + chord_to_center;
    } else {
        // ︶ — apex at 90° (bottom), 60° span centered there.
        start_angle = 60;
        end_angle   = 120;
        cy = e->y - chord_to_center;
    }
    int16_t cx = e->x;

    lv_obj_set_size(arc, widget_size, widget_size);
    lv_obj_set_pos(arc, cx - widget_size/2, cy - widget_size/2);
    lv_arc_set_bg_angles(arc, start_angle, end_angle);
    lv_arc_set_value(arc, 0);   // indicator at start; we hide it anyway

    // Kill the widget's bg/border/outline on MAIN — LVGL default theme paints
    // a pink-ish rectangle box around the arc widget by default; remove_style_all
    // at create-time isn't enough because set_value / set_bg_angles can trigger
    // a style refresh that reapplies the class default. Set transparent here
    // every apply, since this is the only path that touches the arc.
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(arc, 0, LV_PART_MAIN);
    lv_obj_set_style_border_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_outline_width(arc, 0, LV_PART_MAIN);
    lv_obj_set_style_outline_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_pad_all(arc, 0, LV_PART_MAIN);

    // The actual visible curve: bg arc on MAIN.
    lv_obj_set_style_arc_color(arc, hex2c(color_hex), LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, thickness, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_MAIN);

    // Kill indicator (would draw on top of bg arc) + knob (default circle marker).
    lv_obj_set_style_arc_opa(arc, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(arc, 0, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_border_width(arc, 0, LV_PART_KNOB);
    lv_obj_set_style_outline_width(arc, 0, LV_PART_KNOB);
    lv_obj_set_style_pad_all(arc, 0, LV_PART_KNOB);
    // NO SHADOW on the arc widget. Shadow is drawn around the widget's
    // rectangular bbox (172×172), not around the arc shape — the inner edge
    // of that shadow looks like a sharp pink rectangle around the eye. If
    // glow is wanted, draw a second wider/lower-opa arc behind this one.
    lv_obj_set_style_shadow_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(arc, 0, LV_PART_MAIN);
}

// Render a comfort arm as an lv_arc with the same 60°-span topology as the
// eye arcs, but anchored on the (start, end) endpoints from the accessory
// spec. Bulges UP (toward control point above midpoint per design spec).
// Chord tilt (small ~5°) is ignored — visually negligible.
static void apply_arm_arc(lv_obj_t* arc, const xq_acc_t* a, uint32_t color_hex) {
    int16_t sx = a->x, sy = a->y;        // start
    int16_t ex = a->w, ey = a->h;        // end (reusing w/h fields per spec)
    int16_t cx = (sx + ex) / 2;
    int16_t cy = (sy + ey) / 2;
    float dx = (float)(ex - sx);
    float dy = (float)(ey - sy);
    int16_t chord_len = (int16_t)sqrtf(dx*dx + dy*dy);
    int16_t thickness = a->extra > 0 ? a->extra : 6;
    if (chord_len < 20) chord_len = 20;

    int16_t R = chord_len;                          // span 60° → chord = R
    int16_t chord_to_center = (R * 866) / 1000;
    int16_t widget_size = R * 2 + thickness * 2;

    // Place widget center BELOW chord midpoint (so arc bulges UP).
    int16_t widget_cx = cx;
    int16_t widget_cy = cy + chord_to_center;

    lv_obj_set_size(arc, widget_size, widget_size);
    lv_obj_set_pos(arc, widget_cx - widget_size/2, widget_cy - widget_size/2);
    lv_arc_set_bg_angles(arc, 240, 300);
    lv_arc_set_value(arc, 0);

    // Strip default theme + indicator + knob (same recipe as eye arc).
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(arc, 0, LV_PART_MAIN);
    lv_obj_set_style_border_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_outline_width(arc, 0, LV_PART_MAIN);
    lv_obj_set_style_outline_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_pad_all(arc, 0, LV_PART_MAIN);
    lv_obj_set_style_shadow_opa(arc, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_shadow_width(arc, 0, LV_PART_MAIN);

    lv_obj_set_style_arc_color(arc, hex2c(color_hex), LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, thickness, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arc, a->opa, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(arc, true, LV_PART_MAIN);

    lv_obj_set_style_arc_opa(arc, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(arc, 0, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_border_width(arc, 0, LV_PART_KNOB);
    lv_obj_set_style_outline_width(arc, 0, LV_PART_KNOB);
    lv_obj_set_style_pad_all(arc, 0, LV_PART_KNOB);
}

// Per-eye dispatch: pick rect vs arc widget based on shape kind, hide the
// other, apply the right configuration.
static void apply_eye(struct xq_face_s* f, bool is_left,
                      const xq_eye_t* e, uint32_t color_hex) {
    lv_obj_t* rect = is_left ? f->eye_left      : f->eye_right;
    lv_obj_t* arc  = is_left ? f->eye_left_arc  : f->eye_right_arc;
    if (e->kind == XQ_SHAPE_ARC_UP || e->kind == XQ_SHAPE_ARC_DN) {
        lv_obj_add_flag(rect, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(arc, LV_OBJ_FLAG_HIDDEN);
        apply_arc_shape(arc, e, color_hex);
    } else {
        lv_obj_add_flag(arc, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(rect, LV_OBJ_FLAG_HIDDEN);
        apply_shape(rect, e, color_hex);
    }
}

// ---- heart composite -------------------------------------------------------
// Heart = two overlapping circle lobes on top + a 45°-rotated square below
// (the rotation makes a diamond whose bottom point becomes the heart's tip).
// Geometry is tuned to match the love.png reference: lobe r ≈ 0.3·size,
// lobes overlap the diamond by ~half, diamond side ≈ 0.47·size.
//
// CRITICAL: lv_obj_set_style_transform_rotation defaults to pivot (0,0) so
// the diamond would drift up-left without an explicit center pivot.
static void build_heart(lv_obj_t* parent_group, int16_t cx_local, int16_t cy_local,
                        int16_t size, uint32_t color_hex) {
    int16_t r          = (size * 30) / 100;   // 18 for size=60 — lobe radius
    int16_t lobe_off_x = (size * 22) / 100;   // 13 — lobe center x-offset
    int16_t lobe_off_y = (size * 25) / 100;   // 15 — lobe center y-offset (above heart center)
    int16_t sq         = (size * 47) / 100;   // 28 — square side (becomes diamond)
    int16_t sq_off_y   = size / 25;           //  2 — diamond center slightly below

    auto make_lobe = [&](int16_t cx, int16_t cy) {
        lv_obj_t* o = lv_obj_create(parent_group);
        lv_obj_remove_style_all(o);
        lv_obj_set_size(o, r*2, r*2);
        lv_obj_set_pos(o, cx - r, cy - r);
        lv_obj_set_style_bg_color(o, hex2c(color_hex), 0);
        lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
        lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
#if XQ_USE_SHADOW_GLOW
        lv_obj_set_style_shadow_color(o, hex2c(color_hex), 0);
        lv_obj_set_style_shadow_width(o, 40, 0);
        lv_obj_set_style_shadow_spread(o, 8, 0);
        lv_obj_set_style_shadow_opa(o, LV_OPA_60, 0);
#endif
    };
    make_lobe(cx_local - lobe_off_x, cy_local - lobe_off_y);
    make_lobe(cx_local + lobe_off_x, cy_local - lobe_off_y);

    lv_obj_t* tip = lv_obj_create(parent_group);
    lv_obj_remove_style_all(tip);
    lv_obj_set_size(tip, sq, sq);
    lv_obj_set_pos(tip, cx_local - sq/2, cy_local + sq_off_y - sq/2);
    lv_obj_set_style_bg_color(tip, hex2c(color_hex), 0);
    lv_obj_set_style_bg_opa(tip, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(tip, 0, 0);
    lv_obj_set_style_transform_pivot_x(tip, sq/2, 0);
    lv_obj_set_style_transform_pivot_y(tip, sq/2, 0);
    lv_obj_set_style_transform_rotation(tip, 450, 0);   // 45° in tenths
    lv_obj_remove_flag(tip, LV_OBJ_FLAG_SCROLLABLE);
#if XQ_USE_SHADOW_GLOW
    lv_obj_set_style_shadow_color(tip, hex2c(color_hex), 0);
    lv_obj_set_style_shadow_width(tip, 30, 0);
    lv_obj_set_style_shadow_spread(tip, 4, 0);
    lv_obj_set_style_shadow_opa(tip, LV_OPA_50, 0);
#endif
}

static void apply_heart_color(lv_obj_t* heart_group, uint32_t color_hex) {
    uint32_t n = lv_obj_get_child_count(heart_group);
    for (uint32_t i = 0; i < n; i++) {
        lv_obj_set_style_bg_color(lv_obj_get_child(heart_group, i), hex2c(color_hex), 0);
    }
}

// ---- Z-glyph labels --------------------------------------------------------
static const lv_font_t* font_for_z_size(int16_t px) {
    // Pick nearest available montserrat size from lv_conf.h enabled set.
    if (px >= 36) return &lv_font_montserrat_38;
    if (px >= 24) return &lv_font_montserrat_28;
    return &lv_font_montserrat_22;
}

// ---- emotion application (geometry snap) -----------------------------------
static void apply_emotion(xq_face_t* f, xq_emotion_t emo) {
    const xq_emotion_def_t* e = &XQ_EMOTIONS[emo];
    uint32_t bg_hex  = xq_bg_for(f, e->family);
    uint32_t eye_hex = xq_eye_color_for(f, e);

    lv_obj_set_style_bg_color(f->root, hex2c(bg_hex), 0);

    bool is_heart = (e->left.kind == XQ_SHAPE_HEART);
    if (is_heart) {
        lv_obj_add_flag(f->eye_left,      LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(f->eye_right,     LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(f->eye_left_arc,  LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(f->eye_right_arc, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(f->heart_l, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(f->heart_r, LV_OBJ_FLAG_HIDDEN);
        apply_heart_color(f->heart_l, eye_hex);
        apply_heart_color(f->heart_r, eye_hex);
    } else {
        lv_obj_add_flag(f->heart_l, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(f->heart_r, LV_OBJ_FLAG_HIDDEN);
        // apply_eye() picks rect vs arc per-eye and hides the other one.
        apply_eye(f, /*is_left=*/true,  &e->left,  eye_hex);
        apply_eye(f, /*is_left=*/false, &e->right, eye_hex);
    }

    // Reset Z labels + arm arcs to hidden, then populate from accessories.
    for (int i = 0; i < 3; i++) lv_obj_add_flag(f->z_labels[i], LV_OBJ_FLAG_HIDDEN);
    for (int i = 0; i < 2; i++) lv_obj_add_flag(f->arm_arcs[i], LV_OBJ_FLAG_HIDDEN);

    // Accessories: ACC_Z → z_labels, ACC_ARM → arm_arcs (lv_arc curves),
    // others → lv_obj acc[] pool (rectangles).
    int z_idx = 0;
    int arm_idx = 0;
    int rect_idx = 0;
    for (int i = 0; i < e->acc_count && i < XQ_MAX_ACC; i++) {
        const xq_acc_t* a = &e->acc[i];
        if (a->kind == XQ_ACC_Z) {
            if (z_idx < 3) {
                lv_obj_t* lab = f->z_labels[z_idx++];
                lv_obj_set_style_text_font(lab, font_for_z_size(a->extra), 0);
                lv_obj_set_style_text_color(lab, hex2c(eye_hex), 0);
                lv_obj_set_style_text_opa(lab, a->opa, 0);
                lv_obj_set_pos(lab, a->x - 12, a->y - a->extra/2);
                lv_label_set_text(lab, "Z");
                lv_obj_remove_flag(lab, LV_OBJ_FLAG_HIDDEN);
            }
        } else if (a->kind == XQ_ACC_ARM) {
            if (arm_idx < 2) {
                lv_obj_t* arm = f->arm_arcs[arm_idx++];
                apply_arm_arc(arm, a, eye_hex);
                lv_obj_remove_flag(arm, LV_OBJ_FLAG_HIDDEN);
            }
        } else if (rect_idx < XQ_MAX_ACC) {
            apply_accessory(f->acc[rect_idx], a, eye_hex);
            lv_obj_remove_flag(f->acc[rect_idx], LV_OBJ_FLAG_HIDDEN);
            rect_idx++;
        }
    }
    for (int i = rect_idx; i < XQ_MAX_ACC; i++) {
        lv_obj_add_flag(f->acc[i], LV_OBJ_FLAG_HIDDEN);
    }
    f->current = emo;
}

// ---- crossfade -------------------------------------------------------------
static void stage_opa_cb(void* var, int32_t v) {
    lv_obj_set_style_opa((lv_obj_t*)var, (lv_opa_t)v, 0);
}

static void xfade_phase1_done(lv_anim_t* a) {
    xq_face_t* f = (xq_face_t*)lv_anim_get_user_data(a);
    apply_emotion(f, f->pending);
    // Phase 2: fade in over half the configured xfade duration.
    uint16_t half = f->xfade_dur_ms / 2;
    if (half < 50) half = 50;
    lv_anim_t in_a;
    lv_anim_init(&in_a);
    lv_anim_set_var(&in_a, f->stage);
    lv_anim_set_exec_cb(&in_a, stage_opa_cb);
    lv_anim_set_values(&in_a, 0, LV_OPA_COVER);
    lv_anim_set_duration(&in_a, half);
    lv_anim_set_path_cb(&in_a, lv_anim_path_ease_out);
    lv_anim_set_user_data(&in_a, f);
    lv_anim_set_completed_cb(&in_a, [](lv_anim_t* aa){
        xq_face_t* face = (xq_face_t*)lv_anim_get_user_data(aa);
        face->xfade_active = false;
    });
    lv_anim_start(&in_a);
}

void xq_face_set_emotion_ex(xq_face_t* f, xq_emotion_t emo, uint16_t duration_ms) {
    if (!f || emo >= XQ_EMOTION_COUNT) return;
    if (f->xfade_active) {
        // Replace pending; let current transition finish to its (now stale) target.
        f->pending = emo;
        return;
    }
    if (emo == f->current) return;
    if (duration_ms < 100) duration_ms = 100;
    f->pending = emo;
    f->xfade_active = true;
    f->xfade_dur_ms = duration_ms;
    // Phase 1: fade out current over half the configured duration.
    uint16_t half = duration_ms / 2;
    lv_anim_t out_a;
    lv_anim_init(&out_a);
    lv_anim_set_var(&out_a, f->stage);
    lv_anim_set_exec_cb(&out_a, stage_opa_cb);
    lv_anim_set_values(&out_a, LV_OPA_COVER, 0);
    lv_anim_set_duration(&out_a, half);
    lv_anim_set_path_cb(&out_a, lv_anim_path_ease_in);
    lv_anim_set_user_data(&out_a, f);
    lv_anim_set_completed_cb(&out_a, xfade_phase1_done);
    lv_anim_start(&out_a);
}

void xq_face_set_emotion(xq_face_t* f, xq_emotion_t emo) {
    xq_face_set_emotion_ex(f, emo, 600);  // legacy default (used by arc steps)
}

void xq_face_set_emotion_instant(xq_face_t* f, xq_emotion_t emo) {
    if (!f || emo >= XQ_EMOTION_COUNT) return;
    // Cancel any in-flight crossfade animations on the stage.
    lv_anim_delete(f->stage, stage_opa_cb);
    lv_obj_set_style_opa(f->stage, LV_OPA_COVER, 0);
    f->xfade_active = false;
    apply_emotion(f, emo);
}

// ---- blink -----------------------------------------------------------------
static void blink_timer_cb(lv_timer_t* t) {
    xq_face_t* f = (xq_face_t*)lv_timer_get_user_data(t);
    if (!f->blink_on) {
        // Disabled — just reschedule far in the future and bail.
        lv_timer_set_period(t, 5000);
        return;
    }
    // Skip blink when emotion already has near-closed eyes.
    if (f->current == XQ_SLEEP || f->current == XQ_SLEEPY) {
        lv_timer_set_period(t, 3500 + (rand() % 3500));
        return;
    }
    if (!f->blink_active && !f->xfade_active) {
        // Snap eyes to thin bar (preserve eye color). For arc emotions, also
        // hide the arc widgets and reveal the rect eye objs so the BAR stays
        // visible during the blink window.
        const xq_emotion_def_t* e = &XQ_EMOTIONS[f->current];
        uint32_t eye_hex = xq_eye_color_for(f, e);
        if (e->left.kind != XQ_SHAPE_HEART) {
            lv_obj_add_flag(f->eye_left_arc,  LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(f->eye_right_arc, LV_OBJ_FLAG_HIDDEN);
            lv_obj_remove_flag(f->eye_left,  LV_OBJ_FLAG_HIDDEN);
            lv_obj_remove_flag(f->eye_right, LV_OBJ_FLAG_HIDDEN);
            xq_eye_t shut_l = { XQ_SHAPE_BAR, 165, 230, 120, 6, 0 };
            xq_eye_t shut_r = { XQ_SHAPE_BAR, 315, 230, 120, 6, 0 };
            apply_shape(f->eye_left,  &shut_l, eye_hex);
            apply_shape(f->eye_right, &shut_r, eye_hex);
        }
        f->blink_active = true;
        lv_timer_set_period(t, 140);
    } else if (f->blink_active) {
        // Restore current emotion.
        apply_emotion(f, f->current);
        f->blink_active = false;
        lv_timer_set_period(t, 3500 + (rand() % 3500));
    }
}

// ---- float -----------------------------------------------------------------
static void float_anim_cb(void* var, int32_t v) {
    lv_obj_set_style_translate_y((lv_obj_t*)var, v, 0);
}

static void start_float(xq_face_t* f) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, f->stage);
    lv_anim_set_exec_cb(&a, float_anim_cb);
    lv_anim_set_values(&a, 0, -6);
    lv_anim_set_duration(&a, 2250);
    lv_anim_set_reverse_duration(&a, 2250);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
}

// ---- create / destroy ------------------------------------------------------
xq_face_t* xq_face_create(lv_obj_t* parent) {
    xq_face_t* f = (xq_face_t*)lv_malloc(sizeof(xq_face_t));
    if (!f) return NULL;
    memset(f, 0, sizeof(*f));
    f->theme = XQ_THEME_COLOR;

    f->root = lv_obj_create(parent);
    lv_obj_remove_style_all(f->root);
    lv_obj_set_size(f->root, 480, 480);
    lv_obj_set_pos(f->root, 0, 0);
    lv_obj_set_style_bg_color(f->root, hex2c(XQ_BG_SOLID_HEX[XQ_FAMILY_COOL]), 0);
    lv_obj_set_style_bg_opa(f->root, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(f->root, 28, 0);
    lv_obj_remove_flag(f->root, LV_OBJ_FLAG_SCROLLABLE);

    f->stage = lv_obj_create(f->root);
    lv_obj_remove_style_all(f->stage);
    lv_obj_set_size(f->stage, 480, 480);
    lv_obj_set_pos(f->stage, 0, 0);
    lv_obj_remove_flag(f->stage, LV_OBJ_FLAG_SCROLLABLE);

    f->eye_left  = lv_obj_create(f->stage);
    f->eye_right = lv_obj_create(f->stage);
    lv_obj_remove_style_all(f->eye_left);
    lv_obj_remove_style_all(f->eye_right);
    lv_obj_remove_flag(f->eye_left,  LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(f->eye_right, LV_OBJ_FLAG_SCROLLABLE);

    // Arc-style eyes for ARC_UP / ARC_DN emotions. Pre-created hidden;
    // apply_eye() shows + configures them per emotion.
    f->eye_left_arc  = lv_arc_create(f->stage);
    f->eye_right_arc = lv_arc_create(f->stage);
    lv_obj_remove_style_all(f->eye_left_arc);
    lv_obj_remove_style_all(f->eye_right_arc);
    lv_obj_remove_flag(f->eye_left_arc,  LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(f->eye_right_arc, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(f->eye_left_arc,  LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(f->eye_right_arc, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(f->eye_left_arc,  LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(f->eye_right_arc, LV_OBJ_FLAG_HIDDEN);

    for (int i = 0; i < XQ_MAX_ACC; i++) {
        f->acc[i] = lv_obj_create(f->stage);
        lv_obj_remove_style_all(f->acc[i]);
        lv_obj_add_flag(f->acc[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(f->acc[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    for (int i = 0; i < 3; i++) {
        f->z_labels[i] = lv_label_create(f->stage);
        lv_obj_add_flag(f->z_labels[i], LV_OBJ_FLAG_HIDDEN);
        lv_label_set_text(f->z_labels[i], "Z");
    }

    // Heart composites — create once, hide unless LOVE.
    f->heart_l = lv_obj_create(f->stage);
    lv_obj_remove_style_all(f->heart_l);
    lv_obj_set_size(f->heart_l, 80, 80);
    lv_obj_set_pos(f->heart_l, 165 - 40, 230 - 40);
    lv_obj_remove_flag(f->heart_l, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(f->heart_l, LV_OBJ_FLAG_HIDDEN);
    build_heart(f->heart_l, 40, 40, 60, HEX_PINK);

    f->heart_r = lv_obj_create(f->stage);
    lv_obj_remove_style_all(f->heart_r);
    lv_obj_set_size(f->heart_r, 80, 80);
    lv_obj_set_pos(f->heart_r, 315 - 40, 230 - 40);
    lv_obj_remove_flag(f->heart_r, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(f->heart_r, LV_OBJ_FLAG_HIDDEN);
    build_heart(f->heart_r, 40, 40, 60, HEX_PINK);

    // Comfort arms — pre-create as lv_arc widgets, hidden by default.
    for (int i = 0; i < 2; i++) {
        f->arm_arcs[i] = lv_arc_create(f->stage);
        lv_obj_remove_style_all(f->arm_arcs[i]);
        lv_obj_remove_flag(f->arm_arcs[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_remove_flag(f->arm_arcs[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(f->arm_arcs[i], LV_OBJ_FLAG_HIDDEN);
    }

    f->blink_on = XQ_ENABLE_BLINK;
    f->float_on = XQ_ENABLE_FLOAT;
    f->blink_active = false;
    f->xfade_active = false;
    f->xfade_dur_ms = 600;
    f->current = XQ_NEUTRAL;
    f->pending = XQ_NEUTRAL;

    apply_emotion(f, XQ_NEUTRAL);

    if (f->blink_on) {
        f->blink_timer = lv_timer_create(blink_timer_cb, 4500, f);
    }
    if (f->float_on) start_float(f);

    return f;
}

void xq_face_destroy(xq_face_t* f) {
    if (!f) return;
    if (f->blink_timer) lv_timer_delete(f->blink_timer);
    lv_anim_delete(f->stage, float_anim_cb);
    lv_anim_delete(f->stage, stage_opa_cb);
    lv_obj_delete(f->root);
    lv_free(f);
}

void xq_face_set_theme(xq_face_t* f, xq_theme_t t) {
    if (!f) return;
    f->theme = t;
    apply_emotion(f, f->current);
}

xq_emotion_t xq_face_get_emotion(const xq_face_t* f) {
    return f ? f->current : XQ_NEUTRAL;
}

void xq_face_enable_blink(xq_face_t* f, bool en) { if (f) f->blink_on = en; }
void xq_face_enable_float(xq_face_t* f, bool en) {
    if (!f) return;
    f->float_on = en;
    if (!en) {
        lv_anim_delete(f->stage, float_anim_cb);
        lv_obj_set_style_translate_y(f->stage, 0, 0);
    } else {
        start_float(f);
    }
}
