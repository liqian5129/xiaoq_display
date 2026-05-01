# CMP-01 · Design Rationale

A short defense of the choices behind the AI Working Companion device UI.

## Typography — JetBrains Mono

The user is a senior engineer. Their editor, terminal, and PRs are already monospace; the device should feel like another window of their stack, not a consumer gadget. JetBrains Mono is open-licensed, ships in nearly every dev's font cache, has a generous x-height that survives at 11px on a 480×480 IPS panel, and renders cleanly through LVGL's bitmap-font pipeline (which prefers fixed cell widths). I scoped the scale to four sizes — display 56 / title 22 / body 14 / label 11 — because more sizes invite hierarchy bugs at peripheral-vision distance, where you only get to read one thing at a time. IBM Plex Mono and Inter are exposed as Tweaks so the choice is defensible.

## Spacing — 4/8/16/24/32

Pure 4-multiple grid. LVGL renders at integer pixels, so any spacing value that isn't a multiple of 4 produces sub-pixel jitter on RGB565. Outer screen padding is 32; meta line gutter is 8; chip-internal padding is 12 only on the command box. Five tokens is the floor — fewer than that and dense states (busy, attention) collapse.

## Motion — restrained, semantic

Three durations cover everything: 150 fast / 300 medium / 2000 breath. State entry uses 300ms ease-in-out so screen transitions feel intentional but not slow. The 2000ms breath is the device's heartbeat — it ties idle background, attention border pulse, and busy progress increments to the same metronome so the device reads as one calm system. Failed gets a 320ms damped shake — once, never repeated — because shake-on-loop reads as alarm; shake-once reads as "ugh".

## Border ring — color is urgency, motion is decision

Most states have no border ring. Attention pulses orange (decision pending). Failed is steady red (awareness, not action). This is the single most defensible UX choice on the device: pulse means "you need to do something", color means "here's what kind of thing".

## Layout — Direction D · split

Character left / info right. The character carries the mood, the column carries the data. Senior devs glance, parse, return — they don't dwell. A split lets them read both halves in one saccade without the character ever blocking text.
