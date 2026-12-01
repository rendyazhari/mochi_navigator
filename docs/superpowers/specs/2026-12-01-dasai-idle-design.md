# Dasai idle face (design)

Status: awaiting approval. Nothing built yet.

## Intent
Idle display shows a "mochi dasai" animated face (cute expressions) instead of cycling time/weather/forecast/eye. Later a button will trigger reactions, like a Mochi Dasai toy. The old flow must stay available via flags.

## Goals
- New `display_dasai.cpp/h` holds all dasai code.
- `config.h` flags:
  - `ENABLE_DASAI`: 1 = dasai face, 0 = `display_eye` (existing).
  - `ENABLE_AUTO_DISPLAY_MODE`: 1 = current rotating idle cycle (dasai replaces the eye face when `ENABLE_DASAI`=1), 0 = idle shows only dasai or eye.
- `config.h` parameters: `DASAI_FPS` (default 24), `DASAI_IDLE_DELAY_MS` (default 5000, time on the still idle expression between animations).
- Frames are scalable: add or remove expressions without touching firmware code.
- Hook for a future button: `dasaiTrigger(clipId)`; not wired to any pin now.

## Non-goals / anti-goals
- No button wiring, no new libraries, no partition change.
- Notification and navigation priority/behaviour unchanged. The `display_eye` code stays untouched.
- Must not break the existing flow: with `ENABLE_DASAI`=0 and `ENABLE_AUTO_DISPLAY_MODE`=1 behaviour equals today's.

## Source and facts
- Source: `/Users/rendy/Downloads/hinhdongesp32` (772 frames, 128x64, 1024 B each, 24 FPS, montage of many expressions). Same Adafruit `drawBitmap` format; I2C pins 20/21 already match `code.ino`.
- Raw 772 frames = 790 KB; free flash ~630 KB. Delta+RLE for all frames ~128 KB.

## Approaches considered
1. Raw frames (100 KB for 100 frames): simple, but too few frames and a visible loop jump.
2. Per-frame RLE (313 KB): stateless, bigger.
3. Delta+RLE per clip with keyframe at clip start (~130-140 KB): chosen as recommended; full animation kept, random clip start possible.
(Approach pending the user's final OK.)

## Design
**Data pipeline (scalability):**
- `tools/dasai/clips.json` manifest: list of clips `{name, role: "idle"|"reaction", frames: [start, end]}` over the source frame set.
- `tools/dasai/gen_dasai.py` reads source frames + manifest and writes `code/dasai_frames.h`: one packed `PROGMEM` byte blob (each clip = full keyframe + XOR-delta frames, RLE-coded) plus a clip table `{offset, frame_count, role}` and `DASAI_CLIP_COUNT`. Script prints total flash cost and warns above a budget.
- Add/remove/trim an expression = edit manifest (or replace source frames) and rerun the script. Firmware loops over `DASAI_CLIP_COUNT`; no hardcoded counts.
- Generated header is committed so builds need no Python.

**Firmware (`display_dasai.cpp`):**
- States: IDLE_HOLD (still first frame of the idle clip for `DASAI_IDLE_DELAY_MS`) -> PLAYING (decode one frame per `1000/DASAI_FPS` ms into a 1 KB buffer, `drawBitmap`) -> back to IDLE_HOLD.
- Clip choice: random among reactions now; `dasaiTrigger(clipId)` overrides later.
- `displayDasai()` is non-blocking, matches the existing per-face function style.
- `display_manager`: add `MODE_DASAI`; idle mode selection honours the two flags; shorter `delay(50)` only while dasai is active so `DASAI_FPS` is reachable; redraw cadence rule for the new mode.

## My calls (not user-decided)
- Clip boundaries chosen automatically at neutral-face frames, then shown (frame list + contact sheet) for the user to correct.
- Source frames are not committed (6 MB text); manifest + generated header are. If future edits need the sources, keep them in the same external folder or pack them later.
- Defaults in `config.h` after the change: `ENABLE_DASAI` 1, `ENABLE_AUTO_DISPLAY_MODE` 0.

## Left to builder
Exact RLE byte format, clip-boundary detection threshold, random selection details, flash-budget warning value.
