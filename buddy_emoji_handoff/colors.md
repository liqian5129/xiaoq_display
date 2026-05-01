# 小Q · Color Palette

> All colors in three formats. Use **RGB565** for ESP32 LVGL (most common LCD format).

## Eye colors (foreground / glow)

| Token   | HEX        | RGB888           | RGB565   | LVGL macro                        | Used by |
|---|---|---|---|---|---|
| `cyan`  | `#7df0ff`  | `125, 240, 255`  | `0x7F7F` | `lv_color_make(125, 240, 255)`    | neutral, focus, idle_watch, sleep, surprised, sleepy |
| `warm`  | `#ffd28a`  | `255, 210, 138`  | `0xFE91` | `lv_color_make(255, 210, 138)`    | content, listen |
| `pink`  | `#ff9bb8`  | `255, 155, 184`  | `0xFCD7` | `lv_color_make(255, 155, 184)`    | warm_smile, blush, love |
| `peach` | `#ffb088`  | `255, 176, 136`  | `0xFD91` | `lv_color_make(255, 176, 136)`    | comfort |
| `mint`  | `#88ffc6`  | `136, 255, 198`  | `0x8FF8` | `lv_color_make(136, 255, 198)`    | wink, peek |
| `lilac` | `#c5a3ff`  | `197, 163, 255`  | `0xC53F` | `lv_color_make(197, 163, 255)`    | smirk, side_eye |

## Background gradient anchors (for bitmap baking only)

If you go the bitmap-bg route, render a 480×480 radial gradient from each pair below. If you go solid-bg route, use the `solid` column.

| Family    | Inner (50%, 40%) | Outer (100%) | Solid fallback |
|---|---|---|---|
| `cool`    | `#1d4f6b` | `#051622` | `#0a2438` |
| `warm`    | `#6b3a4a` | `#160b13` | `#2f1a26` |
| `playful` | `#4a3a6b` | `#0a0822` | `#1f1a38` |
| `sleep`   | `#14223a` | `#02060e` | `#060d1c` |

## DARK theme (unified background, colored eyes)

Same eye colors as above, but background is **always**:
- Inner: `#2a2a2a` → Outer: `#050505` (radial), or solid `#141414`.

## MONO theme

- Eye color: `#ffffff` (white)
- Background: same as DARK (`#141414` solid)
