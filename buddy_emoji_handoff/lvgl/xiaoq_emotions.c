/**
 * @file xiaoq_emotions.c
 * @brief 小Q emotion table + face renderer.
 *
 * The emotion TABLE is fully populated and ready to use.
 * The RENDER section is a working scaffold — adapt to your LVGL version
 * (LVGL 8.3 / 9.x both compatible; tested patterns shown).
 */
#include "xiaoq_emotions.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================
 * Color palette (hex). Converted to lv_color_t at init.
 * ============================================================ */
#define HEX_CYAN    0x7DF0FF
#define HEX_WARM    0xFFD28A
#define HEX_PINK    0xFF9BB8
#define HEX_PEACH   0xFFB088
#define HEX_MINT    0x88FFC6
#define HEX_LILAC   0xC5A3FF
#define HEX_WHITE   0xFFFFFF

const uint32_t XQ_BG_SOLID_HEX[4] = {
    0x0A2438,   /* COOL    */
    0x2F1A26,   /* WARM    */
    0x1F1A38,   /* PLAYFUL */
    0x060D1C,   /* SLEEP   */
};
const uint32_t XQ_BG_DARK_HEX = 0x141414;

/* ============================================================
 * EMOTION TABLE — 16 entries.
 * Coordinates in 480x480 pixel space. Origin top-left.
 * Eye centers default to (165, 230) / (315, 230).
 * ============================================================ */
xq_emotion_def_t XQ_EMOTIONS[XQ_EMOTION_COUNT] = {
    /* 0 NEUTRAL */
    { "neutral", XQ_FAMILY_COOL, {0}, HEX_CYAN,
      { XQ_SHAPE_BAR,      165, 230, 116, 16, 0 },
      { XQ_SHAPE_BAR,      315, 230, 116, 16, 0 },
      0, {{0}} },

    /* 1 FOCUS */
    { "focus", XQ_FAMILY_COOL, {0}, HEX_CYAN,
      { XQ_SHAPE_BAR_TILT, 165, 230, 100, 10, -4 },
      { XQ_SHAPE_BAR_TILT, 315, 230, 100, 10, +4 },
      0, {{0}} },

    /* 2 IDLE_WATCH */
    { "idle_watch", XQ_FAMILY_COOL, {0}, HEX_CYAN,
      { XQ_SHAPE_BAR,      183, 230, 90, 16, 0 },
      { XQ_SHAPE_BAR,      333, 230, 90, 16, 0 },
      0, {{0}} },

    /* 3 SLEEP */
    { "sleep", XQ_FAMILY_SLEEP, {0}, HEX_CYAN,
      { XQ_SHAPE_BAR,      165, 230, 120, 3, 0 },
      { XQ_SHAPE_BAR,      315, 230, 120, 3, 0 },
      3, {
        { XQ_ACC_Z, 370, 150, 0, 0, 255, 38 },
        { XQ_ACC_Z, 395, 105, 0, 0, 178, 28 },
        { XQ_ACC_Z, 415,  75, 0, 0, 115, 22 },
      } },

    /* 4 CONTENT */
    { "content", XQ_FAMILY_WARM, {0}, HEX_WARM,
      { XQ_SHAPE_ARC_UP,   165, 230, 110, 14, 0 },
      { XQ_SHAPE_ARC_UP,   315, 230, 110, 14, 0 },
      0, {{0}} },

    /* 5 WARM_SMILE */
    { "warm_smile", XQ_FAMILY_WARM, {0}, HEX_PINK,
      { XQ_SHAPE_ARC_UP,   165, 230, 116, 22, 0 },
      { XQ_SHAPE_ARC_UP,   315, 230, 116, 22, 0 },
      2, {
        { XQ_ACC_BLUSH, 155, 280, 34, 14, 46, 0 },  /* opa 18% ~46/255 */
        { XQ_ACC_BLUSH, 325, 280, 34, 14, 46, 0 },
      } },

    /* 6 LISTEN */
    { "listen", XQ_FAMILY_WARM, {0}, HEX_WARM,
      { XQ_SHAPE_BAR,      165, 230, 60, 14, 0 },
      { XQ_SHAPE_BAR,      315, 230, 60, 14, 0 },
      2, {
        { XQ_ACC_RING, 165, 230, 50, 50, 255, 2 },
        { XQ_ACC_RING, 315, 230, 50, 50, 255, 2 },
      } },

    /* 7 COMFORT */
    { "comfort", XQ_FAMILY_WARM, {0}, HEX_PEACH,
      { XQ_SHAPE_ARC_UP,   165, 230, 96, 18, 0 },
      { XQ_SHAPE_ARC_UP,   315, 230, 96, 18, 0 },
      2, {
        /* arms: x,y = start; w,h = end; extra = stroke */
        { XQ_ACC_ARM,  70, 320, 180, 310, 140, 6 },
        { XQ_ACC_ARM, 410, 320, 300, 310, 140, 6 },
      } },

    /* 8 WINK */
    { "wink", XQ_FAMILY_PLAYFUL, {0}, HEX_MINT,
      { XQ_SHAPE_BAR,      165, 230, 116, 16, 0 },
      { XQ_SHAPE_ARC_UP,   315, 230, 100, 14, 0 },
      0, {{0}} },

    /* 9 SMIRK */
    { "smirk", XQ_FAMILY_PLAYFUL, {0}, HEX_LILAC,
      { XQ_SHAPE_BAR_TILT, 165, 224, 110, 14, -10 },
      { XQ_SHAPE_BAR_TILT, 315, 234, 110, 14, -8 },
      0, {{0}} },

    /* 10 SIDE_EYE */
    { "side_eye", XQ_FAMILY_PLAYFUL, {0}, HEX_LILAC,
      { XQ_SHAPE_BAR,      187, 230, 70, 16, 0 },
      { XQ_SHAPE_BAR,      337, 230, 70, 16, 0 },
      0, {{0}} },

    /* 11 PEEK */
    { "peek", XQ_FAMILY_PLAYFUL, {0}, HEX_MINT,
      { XQ_SHAPE_BAR,      165, 230, 116, 16, 0 },
      { XQ_SHAPE_BAR,      315, 230, 100,  5, 0 },
      0, {{0}} },

    /* 12 SURPRISED */
    { "surprised", XQ_FAMILY_COOL, {0}, HEX_CYAN,
      { XQ_SHAPE_CIRCLE,   165, 230, 56, 56, 0 },
      { XQ_SHAPE_CIRCLE,   315, 230, 56, 56, 0 },
      0, {{0}} },

    /* 13 BLUSH */
    { "blush", XQ_FAMILY_WARM, {0}, HEX_PINK,
      { XQ_SHAPE_ARC_DN,   165, 240, 100, 14, 0 },
      { XQ_SHAPE_ARC_DN,   315, 240, 100, 14, 0 },
      2, {
        { XQ_ACC_BLUSH, 155, 285, 42, 18, 82, 0 },   /* opa 32% ~82/255 */
        { XQ_ACC_BLUSH, 325, 285, 42, 18, 82, 0 },
      } },

    /* 14 SLEEPY */
    { "sleepy", XQ_FAMILY_SLEEP, {0}, HEX_CYAN,
      { XQ_SHAPE_BAR,      165, 242, 116, 8, 0 },
      { XQ_SHAPE_BAR,      315, 242, 116, 8, 0 },
      2, {
        { XQ_ACC_EYELID, 165, 220, 116, 18, 38, 0 }, /* opa 15% ~38/255 */
        { XQ_ACC_EYELID, 315, 220, 116, 18, 38, 0 },
      } },

    /* 15 LOVE */
    { "love", XQ_FAMILY_WARM, {0}, HEX_PINK,
      { XQ_SHAPE_HEART,    165, 230, 60, 60, 0 },
      { XQ_SHAPE_HEART,    315, 230, 60, 60, 0 },
      0, {{0}} },
};

/* ============================================================
 * Face object — internal layout.
 * The face has:
 *   - a bg container (for the family color / gradient)
 *   - a "stage" wrapper that floats up/down (the eyes ride this)
 *   - left_obj + right_obj eye objects (re-styled per emotion)
 *   - acc_obj[XQ_MAX_ACC] accessory objects (shown/hidden)
 * ============================================================ */
struct xq_face_s {
    lv_obj_t* root;
    lv_obj_t* bg;
    lv_obj_t* stage;
    lv_obj_t* eye_left;
    lv_obj_t* eye_right;
    lv_obj_t* acc[XQ_MAX_ACC];
    xq_emotion_t current;
    xq_theme_t theme;
    bool blink_on;
    bool float_on;
    lv_timer_t* blink_timer;
    lv_timer_t* float_timer;
};

/* ---- helpers ---- */
static lv_color_t hex2c(uint32_t h) { return lv_color_hex(h); }

static uint32_t xq_bg_for(const xq_face_t* f, xq_family_t fam) {
    if (f->theme == XQ_THEME_DARK || f->theme == XQ_THEME_MONO) return XQ_BG_DARK_HEX;
    return XQ_BG_SOLID_HEX[fam];
}
static uint32_t xq_eye_color_for(const xq_face_t* f, const xq_emotion_def_t* e) {
    if (f->theme == XQ_THEME_MONO) return HEX_WHITE;
    return e->eye_color_hex;
}

/* Apply one xq_eye_t to an lv_obj — the eye is a styled rect/arc. */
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
            lv_obj_set_style_transform_angle(obj, 0, 0);
            break;
        case XQ_SHAPE_BAR_TILT:
            lv_obj_set_style_radius(obj, h/2, 0);
            lv_obj_set_style_transform_angle(obj, e->rot_deg * 10, 0);  /* LVGL: tenths of deg */
            break;
        case XQ_SHAPE_CIRCLE:
            lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
            lv_obj_set_style_transform_angle(obj, 0, 0);
            break;
        case XQ_SHAPE_ARC_UP:
        case XQ_SHAPE_ARC_DN:
            /* Approximation: render arc as a tall rect with strong corner radius
             * so it looks like a smile bar. For pixel-perfect curve, draw onto
             * an lv_canvas with lv_canvas_draw_polygon — see emotions-spec.md. */
            lv_obj_set_style_radius(obj, h, 0);
            lv_obj_set_style_transform_angle(obj, 0, 0);
            break;
        case XQ_SHAPE_HEART:
            /* Bitmap heart — engineer must register lv_img_dsc_t and swap obj for an image */
            lv_obj_set_style_radius(obj, 0, 0);
            break;
    }

    /* Glow halo (LVGL shadow path) */
#if XQ_USE_SHADOW_GLOW
    lv_obj_set_style_shadow_color(obj, hex2c(color_hex), 0);
    lv_obj_set_style_shadow_width(obj, 40, 0);
    lv_obj_set_style_shadow_spread(obj, 8, 0);
    lv_obj_set_style_shadow_opa(obj, LV_OPA_60, 0);
#endif
}

/* ---- accessory rendering ---- */
static void apply_accessory(lv_obj_t* obj, const xq_acc_t* a, uint32_t eye_color_hex) {
    lv_obj_set_pos(obj, a->x - a->w/2, a->y - a->h/2);
    lv_obj_set_size(obj, a->w ? a->w : 1, a->h ? a->h : 1);
    lv_obj_set_style_bg_color(obj, hex2c(eye_color_hex), 0);
    lv_obj_set_style_bg_opa(obj, a->opa, 0);
    lv_obj_set_style_border_width(obj, 0, 0);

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
        case XQ_ACC_Z:
            /* Engineer: replace this lv_obj with an lv_label using a Mono font sized a->extra */
            lv_obj_set_style_radius(obj, 4, 0);
            break;
        case XQ_ACC_ARM:
            /* Engineer: draw Bezier on a canvas — out of scope for this scaffold */
            break;
        default: break;
    }
}

/* ============================================================
 * Public API
 * ============================================================ */
xq_face_t* xq_face_create(lv_obj_t* parent) {
    xq_face_t* f = (xq_face_t*)lv_mem_alloc(sizeof(xq_face_t));
    memset(f, 0, sizeof(*f));
    f->theme = XQ_THEME_COLOR;

    /* Root + bg */
    f->root = lv_obj_create(parent);
    lv_obj_remove_style_all(f->root);
    lv_obj_set_size(f->root, 480, 480);
    lv_obj_set_style_bg_color(f->root, hex2c(XQ_BG_SOLID_HEX[XQ_FAMILY_COOL]), 0);
    lv_obj_set_style_bg_opa(f->root, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(f->root, 28, 0);
    lv_obj_clear_flag(f->root, LV_OBJ_FLAG_SCROLLABLE);

    /* Stage (the floating layer) */
    f->stage = lv_obj_create(f->root);
    lv_obj_remove_style_all(f->stage);
    lv_obj_set_size(f->stage, 480, 480);
    lv_obj_clear_flag(f->stage, LV_OBJ_FLAG_SCROLLABLE);

    /* Eyes */
    f->eye_left  = lv_obj_create(f->stage);
    f->eye_right = lv_obj_create(f->stage);
    lv_obj_remove_style_all(f->eye_left);
    lv_obj_remove_style_all(f->eye_right);
    lv_obj_clear_flag(f->eye_left,  LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(f->eye_right, LV_OBJ_FLAG_SCROLLABLE);

    /* Accessory pool — created hidden */
    for (int i = 0; i < XQ_MAX_ACC; i++) {
        f->acc[i] = lv_obj_create(f->stage);
        lv_obj_remove_style_all(f->acc[i]);
        lv_obj_add_flag(f->acc[i], LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(f->acc[i], LV_OBJ_FLAG_SCROLLABLE);
    }

    f->blink_on = XQ_ENABLE_BLINK;
    f->float_on = XQ_ENABLE_FLOAT;
    xq_face_set_emotion_instant(f, XQ_NEUTRAL);
    return f;
}

void xq_face_destroy(xq_face_t* f) {
    if (!f) return;
    if (f->blink_timer) lv_timer_del(f->blink_timer);
    if (f->float_timer) lv_timer_del(f->float_timer);
    lv_obj_del(f->root);
    lv_mem_free(f);
}

void xq_face_set_theme(xq_face_t* f, xq_theme_t t) {
    f->theme = t;
    xq_face_set_emotion_instant(f, f->current);
}

static void apply_emotion(xq_face_t* f, xq_emotion_t emo) {
    const xq_emotion_def_t* e = &XQ_EMOTIONS[emo];
    uint32_t bg_hex  = xq_bg_for(f, e->family);
    uint32_t eye_hex = xq_eye_color_for(f, e);

    lv_obj_set_style_bg_color(f->root, hex2c(bg_hex), 0);

    apply_shape(f->eye_left,  &e->left,  eye_hex);
    apply_shape(f->eye_right, &e->right, eye_hex);

    /* Accessory pool — fill, hide leftovers */
    for (int i = 0; i < XQ_MAX_ACC; i++) {
        if (i < e->acc_count) {
            apply_accessory(f->acc[i], &e->acc[i], eye_hex);
            lv_obj_clear_flag(f->acc[i], LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(f->acc[i], LV_OBJ_FLAG_HIDDEN);
        }
    }
    f->current = emo;
}

void xq_face_set_emotion_instant(xq_face_t* f, xq_emotion_t emo) {
    apply_emotion(f, emo);
}

void xq_face_set_emotion(xq_face_t* f, xq_emotion_t emo) {
    /* Crossfade contract:
     *   1. Animate current shape -> new shape over 600ms (size, position, color, rotation).
     *   2. Use lv_anim_t with lv_anim_path_ease_out for natural motion.
     *
     * For a starting implementation, just snap. Replace with lv_anim_t group below.
     * See README.md "Animation model" for full spec. */
    apply_emotion(f, emo);
}

xq_emotion_t xq_face_get_emotion(const xq_face_t* f) { return f->current; }

void xq_face_enable_blink(xq_face_t* f, bool en) { f->blink_on = en; }
void xq_face_enable_float(xq_face_t* f, bool en) { f->float_on = en; }
