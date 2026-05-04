// Ported from buddy_emoji_handoff/lvgl/xiaoq_emotions.h, adapted to LVGL 9.3.
// Public API: xq_face_create / xq_face_set_emotion / xq_face_destroy.
#ifndef XQ_FACE_H
#define XQ_FACE_H

#include <lvgl.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef XQ_USE_BITMAP_BG
#define XQ_USE_BITMAP_BG     0
#endif
#ifndef XQ_USE_SHADOW_GLOW
#define XQ_USE_SHADOW_GLOW   1
#endif
#ifndef XQ_ENABLE_BLINK
#define XQ_ENABLE_BLINK      1
#endif
#ifndef XQ_ENABLE_FLOAT
#define XQ_ENABLE_FLOAT      1
#endif

typedef enum {
    XQ_THEME_COLOR = 0,
    XQ_THEME_DARK  = 1,
    XQ_THEME_MONO  = 2,
} xq_theme_t;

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

typedef enum {
    XQ_FAMILY_COOL = 0,
    XQ_FAMILY_WARM,
    XQ_FAMILY_PLAYFUL,
    XQ_FAMILY_SLEEP,
} xq_family_t;

typedef enum {
    XQ_SHAPE_BAR = 0,
    XQ_SHAPE_BAR_TILT,
    XQ_SHAPE_ARC_UP,
    XQ_SHAPE_ARC_DN,
    XQ_SHAPE_CIRCLE,
    XQ_SHAPE_HEART,
} xq_shape_kind_t;

typedef struct {
    xq_shape_kind_t kind;
    int16_t x, y;
    int16_t w, h;
    int16_t rot_deg;
} xq_eye_t;

typedef enum {
    XQ_ACC_NONE = 0,
    XQ_ACC_BLUSH,
    XQ_ACC_RING,
    XQ_ACC_EYELID,
    XQ_ACC_Z,
    XQ_ACC_ARM,
} xq_acc_kind_t;

typedef struct {
    xq_acc_kind_t kind;
    int16_t x, y;
    int16_t w, h;
    uint8_t opa;
    int16_t extra;
} xq_acc_t;

#define XQ_MAX_ACC 8

typedef struct {
    const char* id_str;
    xq_family_t family;
    lv_color_t  eye_color;
    uint32_t    eye_color_hex;
    xq_eye_t    left;
    xq_eye_t    right;
    uint8_t     acc_count;
    xq_acc_t    acc[XQ_MAX_ACC];
} xq_emotion_def_t;

extern xq_emotion_def_t XQ_EMOTIONS[XQ_EMOTION_COUNT];

// Protocol-side name table (lower_snake_case, no XQ_ prefix). Index matches
// xq_emotion_t. Used by main.cpp's set_face handler for name → enum lookup.
extern const char* const XQ_FACE_NAMES[XQ_EMOTION_COUNT];

// Returns true and sets *out if `name` matches a face. Linear scan — only
// 16 entries, called at most once per set_face command.
bool xq_face_from_name(const char* name, xq_emotion_t* out);

typedef struct xq_face_s xq_face_t;

xq_face_t*   xq_face_create(lv_obj_t* parent);
void         xq_face_destroy(xq_face_t* face);
void         xq_face_set_theme(xq_face_t* face, xq_theme_t theme);
// 600ms is the legacy default (used by arc steps for "scripted" feel). Plain
// set_face from the protocol layer should pass 300 — snappier conversational
// pacing per protocol §3.10.
void         xq_face_set_emotion_ex(xq_face_t* face, xq_emotion_t emo, uint16_t duration_ms);
void         xq_face_set_emotion(xq_face_t* face, xq_emotion_t emo);  // calls _ex with 600
void         xq_face_set_emotion_instant(xq_face_t* face, xq_emotion_t emo);
xq_emotion_t xq_face_get_emotion(const xq_face_t* face);
void         xq_face_enable_blink(xq_face_t* face, bool en);
void         xq_face_enable_float(xq_face_t* face, bool en);

extern const uint32_t XQ_BG_SOLID_HEX[4];
extern const uint32_t XQ_BG_DARK_HEX;

#ifdef __cplusplus
}
#endif
#endif
