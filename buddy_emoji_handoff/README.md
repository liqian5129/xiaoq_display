# 小Q · Emotion System · LVGL Hand-off Package

> Embedded handoff for **小Q** — desktop companion robot emotion system.
> Target: ESP32 + LVGL on a 480×480 round-corner display.
> Generated from the canonical web prototype. **Web is reference, this folder is the build spec.**

## Folder contents

```
handoff/
├── README.md              ← you are here · integration overview
├── emotions-spec.md       ← per-emotion shape + color spec table
├── transitions-spec.md    ← scripted emotion arcs (state machine sequences)
├── colors.md              ← canonical palette in HEX / RGB888 / RGB565
├── preview/               ← 16 PNG references (480×480, COLOR theme)
└── lvgl/
    ├── xiaoq_emotions.h   ← public API
    ├── xiaoq_emotions.c   ← emotion table + render function
    ├── xiaoq_state_machine.h
    └── xiaoq_state_machine.c  ← transition arcs as lv_timer-driven sequences
```

## Quick start (for Claude Code or embedded engineer)

```c
#include "xiaoq_emotions.h"

void app_main(void) {
    lv_obj_t* screen = lv_scr_act();
    xq_face_t* face = xq_face_create(screen);   // creates the screen container
    xq_face_set_emotion(face, XQ_NEUTRAL);       // set emotion (instant)

    // or play a scripted arc:
    xq_play_arc(face, XQ_ARC_PAT);               // "摸摸头" → blush → love → content
}
```

## Display assumptions

- **Resolution:** 480×480, square. Round corners are part of the device bezel — LVGL renders to a 480×480 square framebuffer.
- **Color depth:** RGB565 (most ESP32-S3 LCD setups). All colors in `xiaoq_emotions.c` are pre-converted via `lv_color_hex()`.
- **Coordinate system:** SVG viewBox `0 0 480 480` maps 1:1 to LVGL pixels. Origin top-left, +y down.
- **Anchor points (canonical):**
  - `EYE_X1 = 165`, `EYE_X2 = 315`, `EYE_Y = 230`, eye gap = 150 px
  - default eye bar = 116×16 px, radius 8 (stadium)

## Three things web does that LVGL can't do natively

| Web feature              | Why LVGL can't                          | What to do instead                                                |
|---|---|---|
| **SVG Gaussian blur** (the bloom halo) | LVGL has no real-time blur filter    | Pre-rendered halo bitmap per eye color (~3KB each) OR use `lv_obj_set_style_shadow_*` with wide spread + low opacity. **Recommended: shadow.** |
| **Radial gradient backgrounds**        | LVGL's gradient is linear-only       | Either: (a) static full-screen background bitmap per family (4 bitmaps × ~30KB = acceptable), OR (b) solid color bg from `bg_color` field. Mode toggle in `xq_config.h`. |
| **Heart-eye / z-character / blush ellipses** | Bezier paths and text glyphs       | Pre-rendered as `lv_img_dsc_t` C arrays. See `assets/` (TODO — engineer to bake from preview PNGs using LVGL's image converter). |

## Animation model

- Spontaneous: blink every 3.5–7s (140ms duration), breath halo 3.2s loop, vertical float 4.5s loop.
- Transitions between emotions: 600ms crossfade. In LVGL: animate eye-shape `lv_obj` width/height/x/y/opacity over 600ms with `lv_anim_path_ease_out`, swap colors at midpoint.
- Scripted arcs: see `xiaoq_state_machine.c`. Each step holds for `dur_ms` then transitions to next.

## Build steps

1. Copy `lvgl/` files into your LVGL component / module.
2. Pre-render any bitmap assets (heart, z, blush ellipse) using [LVGL Image Converter](https://lvgl.io/tools/imageconverter), output as `lv_img_dsc_t` C arrays. Drop into `lvgl/assets/`.
3. Include `"xiaoq_emotions.h"` in your app code.
4. Call `xq_face_create()` once, then `xq_face_set_emotion()` or `xq_play_arc()`.
5. Make sure `lv_timer_handler()` runs in your main loop — that drives all animation.

## Memory footprint estimate

| Item                              | Bytes    |
|---|---|
| 16 emotion structs                | ~960     |
| 6 transition arcs (avg 5 steps)   | ~600     |
| Halo shadow params                | const, no RAM |
| Optional: 4 bg bitmaps (RGB565)   | ~480 KB if used (skip on tight RAM) |
| Optional: 4 glyph bitmaps (heart, z, blush, ?, A8 alpha) | ~16 KB |
| **Static (no bitmap bgs)**        | **~18 KB total** |

## Open decisions (please confirm with engineer)

1. **Bg gradient:** bitmap or solid? (bitmap = looks identical to web, costs 480KB flash)
2. **Bloom halo:** LVGL shadow or pre-rendered bitmap? (shadow is "good enough", bitmap is pixel-perfect)
3. **Font:** the `z`-glyphs in sleep emotion — use a font, or bake as bitmap glyphs? (bitmap is smaller if only 1 character used)
