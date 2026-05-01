# 小Q · Transitions Spec

> 6 scripted emotion arcs. Each arc is a sequence of `{emotion, hold_ms}` steps.
> Between steps: 600ms crossfade.

## Arcs

### `XQ_ARC_MORNING` · 早安
> Wake → focus → content
- `XQ_SLEEP`        · hold 1100ms
- `XQ_SLEEPY`       · hold 1100ms
- `XQ_SURPRISED`    · hold  900ms
- `XQ_FOCUS`        · hold 1100ms
- `XQ_CONTENT`      · hold 1100ms
- `XQ_WARM_SMILE`   · hold 1100ms (settle)

### `XQ_ARC_PAT` · 摸摸头
> neutral → blush → love
- `XQ_NEUTRAL`      · hold  950ms
- `XQ_SURPRISED`    · hold  600ms
- `XQ_BLUSH`        · hold 1000ms
- `XQ_WARM_SMILE`   · hold  900ms
- `XQ_LOVE`         · hold 1000ms
- `XQ_CONTENT`      · hold  950ms (settle)

### `XQ_ARC_TEASE` · 调皮
> side eye → smirk → wink
- `XQ_NEUTRAL`      · hold  600ms
- `XQ_SIDE_EYE`     · hold  900ms
- `XQ_SMIRK`        · hold  900ms
- `XQ_WINK`         · hold  800ms
- `XQ_CONTENT`      · hold  950ms (settle)

### `XQ_ARC_GOODNIGHT` · 晚安
> content → sleepy → sleep
- `XQ_WARM_SMILE`   · hold 1100ms
- `XQ_CONTENT`      · hold 1100ms
- `XQ_LISTEN`       · hold 1100ms
- `XQ_SLEEPY`       · hold 1100ms
- `XQ_SLEEP`        · hold ∞ (final state, no settle)

### `XQ_ARC_NOTICED` · 被发现
> observe → peek → blush
- `XQ_IDLE_WATCH`   · hold  950ms
- `XQ_PEEK`         · hold  800ms
- `XQ_SURPRISED`    · hold  500ms
- `XQ_BLUSH`        · hold 1000ms
- `XQ_WARM_SMILE`   · hold  950ms (settle)

### `XQ_ARC_COMFORT` · 安慰
> listen → comfort → content
- `XQ_LISTEN`       · hold 1200ms
- `XQ_COMFORT`      · hold 1500ms
- `XQ_WARM_SMILE`   · hold 1200ms
- `XQ_CONTENT`      · hold 1200ms (settle)

## Interaction map (suggested triggers)

| Input                         | Arc                  |
|---|---|
| Wake-on-touch / button press  | `XQ_ARC_MORNING`     |
| Hand on top sensor / "pat"    | `XQ_ARC_PAT`         |
| Idle 30s with no input        | `XQ_ARC_TEASE` (occasional self-amusement) |
| Long-press / explicit "sleep" | `XQ_ARC_GOODNIGHT`   |
| Microphone detects voice      | `XQ_ARC_NOTICED` then `XQ_ARC_COMFORT` |
| Touch held for 3s (hug)       | `XQ_ARC_COMFORT`     |

## Implementation note

Use `lv_timer_t` registered per-arc. On step N timer fire:
1. Cancel any in-flight crossfade.
2. Kick off `xq_face_set_emotion()` which animates over 600ms.
3. Schedule next timer in `step.hold_ms`.
4. On final step (if `hold_ms == LV_ANIM_FOREVER`), park there.
