# 小Q · Emotion Spec

> 16 emotions. Each is a function of: 2 eye shapes + accessories + colors.
> Coordinates are in 480×480 SVG/LVGL space, origin top-left.
> Eye centers default to `(165, 230)` and `(315, 230)`.

## Shape primitives

| Primitive | Params                        | LVGL implementation                                        |
|---|---|---|
| `BAR`     | x, y, w, h, color             | `lv_obj_t` rect with `radius = h/2` (stadium)              |
| `ARC_UP`  | x, y, w, h, color             | smile curve · `lv_arc_t` 180–360° OR Bezier `lv_canvas_draw_polygon` |
| `ARC_DN`  | x, y, w, h, color             | frown curve · same as ARC_UP, mirrored                     |
| `CIRCLE`  | x, y, r, color                | `lv_obj_t` rect with `w=h=2r, radius=LV_RADIUS_CIRCLE`     |
| `RING`    | x, y, r, color, stroke        | `lv_obj_t` border-only circle                              |
| `BAR_TILT`| x, y, w, h, color, deg        | bar with `lv_obj_set_style_transform_angle(deg*10)` (LVGL uses tenths of degree) |
| `BLUSH`   | x, y, rx, ry, color, alpha    | semi-transparent ellipse, `bg_opa = LV_OPA_30` etc.        |
| `HEART`   | x, y, color                   | pre-rendered `lv_img_dsc_t` (60×60 px) + tint              |
| `Z_GLYPH` | x, y, size, color, alpha      | text label, font Mono Bold                                 |

## Family → background

| Family    | Inner color | Outer color |
|---|---|---|
| cool      | `#1d4f6b`   | `#051622`   |
| warm      | `#6b3a4a`   | `#160b13`   |
| playful   | `#4a3a6b`   | `#0a0822`   |
| sleep     | `#14223a`   | `#02060e`   |

---

## 16 emotions (canonical · COLOR theme)

### Cool family (4)

#### 1 · `XQ_NEUTRAL` · 平静 · neutral
- **Bg family:** cool · **Eye color:** cyan `#7df0ff`
- Left:  `BAR(165, 230, 116, 16)`
- Right: `BAR(315, 230, 116, 16)`

#### 2 · `XQ_FOCUS` · 专注 · focus
- **Bg family:** cool · **Eye color:** cyan `#7df0ff`
- Left:  `BAR_TILT(165, 230, 100, 10, -4°)`
- Right: `BAR_TILT(315, 230, 100, 10, +4°)`

#### 3 · `XQ_IDLE_WATCH` · 观察 · observe
- **Bg family:** cool · **Eye color:** cyan `#7df0ff`
- Left:  `BAR(183, 230, 90, 16)`     ← shifted +18 px right
- Right: `BAR(333, 230, 90, 16)`     ← shifted +18 px right

#### 4 · `XQ_SLEEP` · 休眠 · sleep
- **Bg family:** sleep · **Eye color:** cyan `#7df0ff`
- Left:  `BAR(165, 230, 120, 3)`     ← thin slit
- Right: `BAR(315, 230, 120, 3)`
- Acc:   `Z_GLYPH(370, 150, 38px, opa=100)`, `Z_GLYPH(395, 105, 28px, opa=70)`, `Z_GLYPH(415, 75, 22px, opa=45)`

---

### Warm family (4)

#### 5 · `XQ_CONTENT` · 安然 · content
- **Bg family:** warm · **Eye color:** warm `#ffd28a`
- Left:  `ARC_UP(165, 230, 110, 14)`
- Right: `ARC_UP(315, 230, 110, 14)`

#### 6 · `XQ_WARM_SMILE` · 温柔 · warm smile
- **Bg family:** warm · **Eye color:** pink `#ff9bb8`
- Left:  `ARC_UP(165, 230, 116, 22)`
- Right: `ARC_UP(315, 230, 116, 22)`
- Acc:   `BLUSH(155, 280, rx=34, ry=14, opa=18%)`, `BLUSH(325, 280, rx=34, ry=14, opa=18%)`

#### 7 · `XQ_LISTEN` · 倾听 · listen
- **Bg family:** warm · **Eye color:** warm `#ffd28a`
- Left:  `BAR(165, 230, 60, 14)`
- Right: `BAR(315, 230, 60, 14)`
- Acc:   `RING(165, 230, r=50, stroke=2)`, `RING(315, 230, r=50, stroke=2)`

#### 8 · `XQ_COMFORT` · 抱抱 · comfort
- **Bg family:** warm · **Eye color:** peach `#ffb088`
- Left:  `ARC_UP(165, 230, 96, 18)`
- Right: `ARC_UP(315, 230, 96, 18)`
- Acc:   left arm Bezier from `(70, 320)` curve to `(180, 310)` via `(130, 280)`, stroke 6, opa 55% — same color as eyes
        ; right arm mirrored from `(410, 320)` to `(300, 310)` via `(350, 280)`

---

### Playful family (4)

#### 9 · `XQ_WINK` · 挤眼 · wink
- **Bg family:** playful · **Eye color:** mint `#88ffc6`
- Left:  `BAR(165, 230, 116, 16)`
- Right: `ARC_UP(315, 230, 100, 14)`

#### 10 · `XQ_SMIRK` · 坏笑 · smirk
- **Bg family:** playful · **Eye color:** lilac `#c5a3ff`
- Left:  `BAR_TILT(165, 224, 110, 14, -10°)`   ← y-6, raised
- Right: `BAR_TILT(315, 234, 110, 14, -8°)`    ← y+4, lowered

#### 11 · `XQ_SIDE_EYE` · 瞄一眼 · side eye
- **Bg family:** playful · **Eye color:** lilac `#c5a3ff`
- Left:  `BAR(187, 230, 70, 16)`     ← shifted +22 px
- Right: `BAR(337, 230, 70, 16)`     ← shifted +22 px

#### 12 · `XQ_PEEK` · 偷看 · peek
- **Bg family:** playful · **Eye color:** mint `#88ffc6`
- Left:  `BAR(165, 230, 116, 16)`
- Right: `BAR(315, 230, 100, 5)`     ← half-shut

---

### Reactive (4)

#### 13 · `XQ_SURPRISED` · 惊讶 · surprised
- **Bg family:** cool · **Eye color:** cyan `#7df0ff`
- Left:  `CIRCLE(165, 230, r=28)`
- Right: `CIRCLE(315, 230, r=28)`

#### 14 · `XQ_BLUSH` · 害羞 · blush
- **Bg family:** warm · **Eye color:** pink `#ff9bb8`
- Left:  `ARC_DN(165, 240, 100, 14)`   ← y+10, downward arc
- Right: `ARC_DN(315, 240, 100, 14)`
- Acc:   `BLUSH(155, 285, rx=42, ry=18, opa=32%)`, `BLUSH(325, 285, rx=42, ry=18, opa=32%)`

#### 15 · `XQ_SLEEPY` · 犯困 · sleepy
- **Bg family:** sleep · **Eye color:** cyan `#7df0ff`
- Left:  `BAR(165, 242, 116, 8)`     ← y+12, half-mast
- Right: `BAR(315, 242, 116, 8)`
- Acc:   eyelid hint above each eye — `BAR(165, 220, 116, 18, opa=15%)`, `BAR(315, 220, 116, 18, opa=15%)`

#### 16 · `XQ_LOVE` · 喜欢 · love (easter egg)
- **Bg family:** warm · **Eye color:** pink `#ff9bb8`
- Left:  `HEART(165, 230)`     ← 60×60 bitmap, tint = eye color
- Right: `HEART(315, 230)`

---

## Glow / bloom

Each emotion has an outer halo (the bright glow). On LVGL implement as either:
- **Shadow** (recommended): `lv_obj_set_style_shadow_color(eye, color); shadow_width=40; shadow_opa=LV_OPA_60; shadow_spread=8`
- **Bitmap halo:** pre-render a 200×60 alpha mask (gradient from full to 0 over radius 28) and blit beneath the crisp bar. ~12KB per resolution.

## Blink animation (universal)

When triggered, replace both eyes with `BAR(165, 230, 120, 6)` and `BAR(315, 230, 120, 6)` (color = current eye color) for 140ms, then revert. Schedule next blink in `random(3500–7000)` ms.

## Breath / float (universal idle motion)

- **Float:** translate the entire eye group by `y = -3 + 3*sin(t * 2π / 4500ms)` continuously.
- **Breath halo:** scale the bg radial brightness by `1 + 0.03*sin(t * 2π / 3200ms)` — if bitmap bg, modulate `lv_obj_set_style_opa()` on a top white-radial overlay instead.
