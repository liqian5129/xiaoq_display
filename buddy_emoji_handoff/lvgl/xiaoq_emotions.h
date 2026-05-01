/**
 * @file xiaoq_emotions.h
 * @brief 小Q (XiaoQ) emotion system — public API.
 *
 * Target: ESP32 + LVGL 8.x / 9.x on a 480x480 RGB565 display.
 *
 * Usage:
 *   xq_face_t* face = xq_face_create(lv_scr_act());
 *   xq_face_set_emotion(face, XQ_NEUTRAL);
 *   xq_play_arc(face, XQ_ARC_PAT);
 */
#ifndef XIAOQ_EMOTIONS_H
#define XIAOQ_EMOTIONS_H

#include "lvgl.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
 * Configuration — flip these to trade memory vs fidelity.
 * ============================================================ */
#ifndef XQ_USE_BITMAP_BG
#define XQ_USE_BITMAP_BG     0   /* 0 = solid bg, 1 = pre-rendered radial bitmap (~480KB flash) */
#endif

#ifndef XQ_USE_SHADOW_GLOW
#define XQ_USE_SHADOW_GLOW   1   /* 1 = LVGL shadow halo (cheap), 0 = bitmap halo */
#endif

#ifndef XQ_ENABLE_BLINK
#define XQ_ENABLE_BLINK      1
#endif

#ifndef XQ_ENABLE_FLOAT
#define XQ_ENABLE_FLOAT      1   /* y-axis float */
#endif

/* ============================================================
 * Theme
 * ============================================================ */
typedef enum {
    XQ_THEME_COLOR = 0,    /* family-tinted bg + colored eyes */
    XQ_THEME_DARK  = 1,    /* unified dark bg + colored eyes */
    XQ_THEME_MONO  = 2,    /* unified dark bg + white eyes */
} xq_theme_t;

/* ============================================================
 * Emotions — keep order in sync with XQ_EMOTIONS[] table.
 * ============================================================ */
typedef enum {
    XQ_NEUTRAL = 0,
    XQ_FOCUS,
    XQ_IDLE_WATCH,
    XQ_SLEEP,
    XQ_CONTENT,
    XQ_WARM_SMILE,
    XQ_LISTEN,
    XQ_COMFORT,
    XQ_WINK,
    XQ_SMIRK,
    XQ_SIDE_EYE,
    XQ_PEEK,
    XQ_SURPRISED,
    XQ_BLUSH,
    XQ_SLEEPY,
    XQ_LOVE,
    XQ_EMOTION_COUNT
} xq_emotion_t;

/* ============================================================
 * Family — drives background gradient
 * ============================================================ */
typedef enum {
    XQ_FAMILY_COOL = 0,
    XQ_FAMILY_WARM,
    XQ_FAMILY_PLAYFUL,
    XQ_FAMILY_SLEEP,
} xq_family_t;

/* ============================================================
 * Eye shape primitive
 * ============================================================ */
typedef enum {
    XQ_SHAPE_BAR = 0,        /* horizontal stadium rect */
    XQ_SHAPE_BAR_TILT,       /* bar rotated by deg/10° */
    XQ_SHAPE_ARC_UP,         /* smile arc */
    XQ_SHAPE_ARC_DN,         /* frown arc */
    XQ_SHAPE_CIRCLE,         /* full circle */
    XQ_SHAPE_HEART,          /* bitmap heart */
} xq_shape_kind_t;

typedef struct {
    xq_shape_kind_t kind;
    int16_t x, y;            /* center */
    int16_t w, h;            /* size; for CIRCLE w=h=2*r */
    int16_t rot_deg;         /* tilt for BAR_TILT, in whole degrees */
} xq_eye_t;

/* ============================================================
 * Accessory — overlays drawn on top
 * ============================================================ */
typedef enum {
    XQ_ACC_NONE = 0,
    XQ_ACC_BLUSH,            /* semi-transparent ellipse */
    XQ_ACC_RING,             /* hollow circle */
    XQ_ACC_EYELID,           /* faint bar above eye */
    XQ_ACC_Z,                /* "z" glyph */
    XQ_ACC_ARM,              /* hugging arm Bezier */
} xq_acc_kind_t;

typedef struct {
    xq_acc_kind_t kind;
    int16_t x, y;
    int16_t w, h;            /* used as rx, ry for ellipse / size for arms */
    uint8_t opa;             /* 0–255 */
    int16_t extra;           /* font size for Z, stroke width for RING/ARM */
} xq_acc_t;

#define XQ_MAX_ACC 8

/* ============================================================
 * Emotion record
 * ============================================================ */
typedef struct {
    const char* id_str;       /* e.g. "neutral" */
    xq_family_t family;
    lv_color_t  eye_color;    /* set at runtime via xq_init_table() */
    uint32_t    eye_color_hex;
    xq_eye_t    left;
    xq_eye_t    right;
    uint8_t     acc_count;
    xq_acc_t    acc[XQ_MAX_ACC];
} xq_emotion_def_t;

extern xq_emotion_def_t XQ_EMOTIONS[XQ_EMOTION_COUNT];

/* ============================================================
 * Face object
 * ============================================================ */
typedef struct xq_face_s xq_face_t;

xq_face_t* xq_face_create(lv_obj_t* parent);
void       xq_face_destroy(xq_face_t* face);

void       xq_face_set_theme(xq_face_t* face, xq_theme_t theme);
void       xq_face_set_emotion(xq_face_t* face, xq_emotion_t emo);  /* 600ms crossfade */
void       xq_face_set_emotion_instant(xq_face_t* face, xq_emotion_t emo);
xq_emotion_t xq_face_get_emotion(const xq_face_t* face);

/* idle micro-animations — on by default */
void       xq_face_enable_blink(xq_face_t* face, bool en);
void       xq_face_enable_float(xq_face_t* face, bool en);

/* ============================================================
 * Family bg colors (used when XQ_USE_BITMAP_BG = 0)
 * ============================================================ */
extern const uint32_t XQ_BG_SOLID_HEX[4];   /* indexed by xq_family_t */
extern const uint32_t XQ_BG_DARK_HEX;        /* unified for DARK + MONO */

#ifdef __cplusplus
}
#endif

#endif /* XIAOQ_EMOTIONS_H */
