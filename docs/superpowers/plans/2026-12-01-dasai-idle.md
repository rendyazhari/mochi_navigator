# Dasai Idle Face Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Idle display shows a Mochi-Dasai-style animated face from a scalable clip set, behind two flags that keep the old flow available.

**Architecture:** An offline Python tool turns the 772 source frames into `code/dasai_frames.h` (clips, delta+RLE). A host-testable header `dasai_codec.h` decodes frames. `display_dasai.cpp` runs a small state machine (hold idle expression, play a clip, repeat). `display_manager.cpp` reuses the existing `MODE_EYE` slot as the "idle face" slot, so the notification/navigation logic is untouched.

**Tech Stack:** Arduino/PlatformIO (ESP32-C3), Adafruit SSD1306, Python 3 (stdlib only), host `g++` for codec test.

**Spec:** `docs/superpowers/specs/2026-12-01-dasai-idle-design.md`

## Global Constraints

- Source frames: `/Users/rendy/Downloads/hinhdongesp32/frames/frame_NNNNN.h` (772 frames, 128x64, 1024 bytes each, row-major MSB-first, the Adafruit `drawBitmap` format). Not committed.
- Flags/params live in `code/config.h`: `ENABLE_DASAI`, `ENABLE_AUTO_DISPLAY_MODE`, `DASAI_FPS` (24), `DASAI_IDLE_DELAY_MS` (5000). Defaults after change: `ENABLE_DASAI 1`, `ENABLE_AUTO_DISPLAY_MODE 0`.
- With `ENABLE_DASAI 0` and `ENABLE_AUTO_DISPLAY_MODE 1`, behaviour must equal today's (including eye in the cycle).
- Notification and navigation priority/behaviour unchanged. `display_eye.cpp` is not edited.
- No new library, no partition change, `platformio.ini` untouched. Flash must stay under the 1,310,720-byte app partition.
- Pins unchanged (`Wire.begin(20, 21)`). Build command: `~/.platformio/penv/bin/pio run`.
- Wire format (shared by encoder and decoder). Each frame is a stream of tokens until 1024 output bytes are produced. Token byte `t`: `t < 0x80` = literal run, the next `t+1` bytes (1..128) are XORed into the frame buffer; `t >= 0x80` = skip `(t - 0x80) + 1` bytes (1..128), buffer unchanged. A clip's first frame is a keyframe: buffer cleared to 0 first. Later frames XOR onto the previous buffer. Frames are stored back to back; no per-frame offsets.

## Review Focus

- Clip with exactly 1 frame (idle clip may be one frame): plays/holds without reading past its data.
- Zero reaction clips in the manifest: dasai stays on idle, no divide-by-zero, no crash.
- `dasaiTrigger(clipId)` with an out-of-range id or while a clip is playing: ignored.
- `millis()` rollover and a long stall (notification shown for seconds): timing uses subtraction, no burst of fast-forward frames after returning.
- `ENABLE_AUTO_DISPLAY_MODE 0` with `ENABLE_EYE_FACE 0`: compile error, not a blank screen.
- Total clip data over the flash budget: generator exits non-zero.

---

### Task 1: Frame codec (host-tested)

**Files:**
- Create: `code/dasai_codec.h`, `tools/dasai/test_codec.cpp`

**Interfaces:**
- Produces: in `code/dasai_codec.h`, header-only, no Arduino includes, `#define DASAI_FRAME_BYTES 1024`, and
  `const uint8_t* dasaiDecodeFrame(const uint8_t* src, uint8_t* buf, bool keyframe);` — applies one frame's tokens to `buf` (cleared first when `keyframe`), returns pointer just past the frame's tokens. Reads `src` via plain dereference, wrapped in macro `DASAI_READ(p)` which is `pgm_read_byte(p)` under `ARDUINO` and `(*(p))` otherwise.

- [ ] **Step 1: Create branch** `git checkout -b dasai-idle`.
- [ ] **Step 2: Write `tools/dasai/test_codec.cpp`** (assert-based, includes `../../code/dasai_codec.h`). Tests:
  - `keyframe_literal_and_skip`: src = `{0x01,0xAA,0xBB}` then 7 tokens `0xFF` (7×128 skipped) then `0xFD` (126 skipped); total output 2+896+126 = 1024. Assert `buf[0]==0xAA`, `buf[1]==0xBB`, rest 0, returned pointer == `src + 11`.
  - `delta_frame_xors`: decode keyframe (all `0x0F` via 8 literal tokens of 128 bytes), then a delta frame with literal `{0x00, 0xFF}` at start plus skips; assert `buf[0]==0xF0`, `buf[1]==0x0F`.
  - `keyframe_clears_old_buffer`: dirty `buf` with 0xFF, decode all-skip keyframe, assert all zero.
- [ ] **Step 3: Run** `g++ -std=c++17 -o /tmp/test_codec tools/dasai/test_codec.cpp && /tmp/test_codec` — expected FAIL (header missing).
- [ ] **Step 4: Implement `dasaiDecodeFrame`** in `code/dasai_codec.h` per the wire format.
- [ ] **Step 5: Re-run** — expected prints `codec ok`, exit 0.
- [ ] **Step 6: Commit** `feat(dasai): frame codec`.

### Task 2: Generator (encode, manifest, budget)

**Files:**
- Create: `tools/dasai/gen_dasai.py`, `tools/dasai/test_gen_dasai.py`

**Interfaces:**
- Produces in `gen_dasai.py`:
  - `load_frames(frames_dir: str) -> list[bytes]` (parse `frame_*.h` hex bytes, sorted by name, each must be 1024 bytes else `ValueError`)
  - `encode_clip(frames: list[bytes]) -> bytes` (wire format above, first frame keyframe)
  - `decode_clip(data: bytes, count: int) -> list[bytes]` (reference decoder for tests)
  - `build_header(frames, manifest: dict, budget_bytes: int) -> str` returns header text; raises `SystemExit` non-zero when data size > `budget_bytes`
  - CLI: `python3 tools/dasai/gen_dasai.py --frames DIR --manifest tools/dasai/clips.json --out code/dasai_frames.h [--budget 400000]`; prints per-clip and total bytes.
- Manifest schema: `{"clips":[{"name":str,"role":"idle"|"reaction","frames":[start,end]}]}` (`end` inclusive). Exactly one `idle` clip required (`ValueError` otherwise); zero reactions allowed.
- Generated header contents: `#define DASAI_FRAME_COUNT_TOTAL`, `enum { DASAI_ROLE_IDLE = 0, DASAI_ROLE_REACTION = 1 };`, `struct DasaiClip { uint32_t offset; uint16_t frames; uint8_t role; };`, `static const uint8_t DASAI_DATA[] PROGMEM = {...};`, `static const DasaiClip DASAI_CLIPS[] = {...};`, `#define DASAI_CLIP_COUNT n`, `#define DASAI_IDLE_CLIP i`. Includes `<stdint.h>` and `<pgmspace.h>` guarded by `ARDUINO`.

- [ ] **Step 1: Write `test_gen_dasai.py`** (plain asserts, runnable as a script). Tests: `test_roundtrip` (random-ish frames incl. all-zero, all-0xFF, identical neighbours → `decode_clip(encode_clip(f), len(f)) == f`); `test_single_frame_clip`; `test_manifest_requires_one_idle` (0 idle and 2 idle both raise `ValueError`); `test_zero_reactions_ok`; `test_budget_exceeded_exits` (tiny budget → `SystemExit` with non-zero code); `test_golden_vector` (all-zero keyframe encodes to exactly eight `0xFF` bytes; frame `[0xAA]+[0]*1023` encodes to `00 AA` + seven `FF` + `FE`).
- [ ] **Step 2: Run** `python3 tools/dasai/test_gen_dasai.py` — expected FAIL (module missing).
- [ ] **Step 3: Implement the interfaces.** Encoder: XOR with previous frame (zeros for keyframe), scan 1024 bytes, emit skip tokens for zero runs and literal tokens for non-zero runs, capping at 128.
- [ ] **Step 4: Run tests** — expected `all ok`, exit 0.
- [ ] **Step 5: Commit** `feat(dasai): clip generator`.

### Task 3: Clip manifest and generated header

**Files:**
- Create: `tools/dasai/clips.json`, `code/dasai_frames.h` (generated)
- Modify: `tools/dasai/gen_dasai.py` (add `suggest` subcommand)

**Interfaces:**
- Produces: `suggest --frames DIR [--threshold N]` prints candidate clip boundaries: frame indices whose pixel difference from frame 0 is below `N` (default 150), grouped into runs, one line per run. Consumes `load_frames`.

- [ ] **Step 1: Add a test** `test_suggest_finds_neutral_frames` to `test_gen_dasai.py` (synthetic frames: neutral at 0, 5, 10; noise elsewhere → returns 5 and 10 boundaries). Run, see FAIL, implement `suggest`, see PASS.
- [ ] **Step 2: Run `suggest`** on the real frames and draft `clips.json`: split at neutral frames, one clip named `idle` (role idle, short run at the start), the rest `reaction` with names like `clip01`.
- [ ] **Step 3: Review checkpoint with the user:** produce a contact sheet PNG per clip (reuse the stdlib PNG writer approach used earlier, scratchpad) and the clip/frame table; ask the user to correct names, roles and boundaries before continuing. Blocking.
- [ ] **Step 4: Generate** `code/dasai_frames.h` with the final manifest. Expected: total data well under 400000 bytes (estimate ~130-140 KB). Record the number.
- [ ] **Step 5: Verify roundtrip against real frames:** a small script (scratchpad) decodes every clip from the generated header's data and asserts equality with the source frames.
- [ ] **Step 6: Commit** `feat(dasai): clip manifest and generated frames`.

### Task 4: `display_dasai` module and config

**Files:**
- Create: `code/display_dasai.h`, `code/display_dasai.cpp`
- Modify: `code/config.h` (add after the face flags)

**Interfaces:**
- Consumes: `dasaiDecodeFrame`, `DASAI_CLIPS`, `DASAI_DATA`, `DASAI_CLIP_COUNT`, `DASAI_IDLE_CLIP`, `DASAI_ROLE_*`, `extern Adafruit_SSD1306 display`.
- Produces (`display_dasai.h`):
  - `void initDasai();` loads the idle clip's first frame into the buffer, state = hold, timestamps from `millis()`.
  - `bool dasaiUpdate(unsigned long now);` advances the state machine; returns true when the frame buffer changed and needs a redraw.
  - `void displayDasai();` draws the current buffer with `display.drawBitmap(0,0,buf,128,64,SSD1306_WHITE)`.
  - `bool dasaiTrigger(uint8_t clipId);` starts clip `clipId` if idle-holding and `clipId < DASAI_CLIP_COUNT` and its role is reaction; returns whether it started.
- `config.h` additions: `ENABLE_DASAI 1`, `ENABLE_AUTO_DISPLAY_MODE 0`, `DASAI_FPS 24`, `DASAI_IDLE_DELAY_MS 5000`, `DASAI_I2C_CLOCK 400000`, plus `#if !ENABLE_AUTO_DISPLAY_MODE && !ENABLE_EYE_FACE` → `#error`. Frame interval is `1000 / DASAI_FPS` ms.
- Behaviour: hold shows the idle clip's frame 0 for `DASAI_IDLE_DELAY_MS`; then picks a reaction at random (`esp_random()`), or stays on hold when none exist; plays frames one per interval (advance by one frame only, never catch up); after the last frame returns to hold and restarts the delay. Elapsed times use `now - last >= interval`.

- [ ] **Step 1: Add config macros and the `#error` guard**, build, confirm `pio run` still passes (nothing includes dasai yet).
- [ ] **Step 2: Implement the module** per the interfaces. `#include "dasai_frames.h"` only in `display_dasai.cpp`.
- [ ] **Step 3: Build** `~/.platformio/penv/bin/pio run` — expected SUCCESS, note flash %.
- [ ] **Step 4: Commit** `feat(dasai): display module and config`.

### Task 5: Wire into display manager and main loop

**Files:**
- Modify: `code/display_manager.cpp`, `code/code.ino`

**Interfaces:** Consumes `initDasai`, `dasaiUpdate`, `displayDasai`, `DASAI_I2C_CLOCK`, flags.

Changes (smallest diff, everything under the flags):
- `display_manager.cpp`: include `display_dasai.h`. `getFirstEnabledFace()` returns `MODE_EYE` first when `!ENABLE_AUTO_DISPLAY_MODE`. In `updateDisplay()` the mode-duration block yields `modeDuration = 0` for all modes when `!ENABLE_AUTO_DISPLAY_MODE` (no cycling). `case MODE_EYE:` calls `ENABLE_DASAI ? displayDasai() : displayEye()`. Redraw rule for `MODE_EYE`: when `ENABLE_DASAI`, call `dasaiUpdate(currentTime)` while in `MODE_EYE` and set `displayNeedsUpdate = true` when it returns true, and drop the 100 ms clause for that mode; otherwise keep the existing 100 ms clause. `initDisplayManager()` calls `initDasai()` when `ENABLE_DASAI`.
- `code.ino`: `Wire.setClock(ENABLE_DASAI ? DASAI_I2C_CLOCK : 100000)`; loop delay is `delay(1)` when `ENABLE_DASAI && currentMode == MODE_EYE`, else `delay(50)`.
- Reason for I2C and delay changes: a full 1 KB frame takes about 100 ms at 100 kHz (max ~10 FPS); 400 kHz is about 25 ms, so 24 FPS is reachable. The SSD1306 supports 400 kHz; not verified on this board's wiring.

- [ ] **Step 1: Build matrix.** For each of (DASAI,AUTO) = (1,0), (0,0), (1,1), (0,1): set flags in `config.h`, run `pio run`, expect SUCCESS. Record flash % for (1,0).
- [ ] **Step 2: Regression diff.** With (0,1), `git diff` of `display_manager.cpp`/`code.ino` must show only no-op changes under that setting (read the diff and confirm each hunk is dead under those flags, except `include` lines). Report any non-dead hunk.
- [ ] **Step 3: Restore defaults** (1,0), rebuild, expect SUCCESS.
- [ ] **Step 4: Update `CLAUDE.md`** architecture section with the new flags, `tools/dasai` workflow (edit `clips.json`, run `gen_dasai.py`), and that `MODE_EYE` is the idle-face slot. Fix its stale line about `ENABLE_FORECAST_FACE` only if changed.
- [ ] **Step 5: Hand-off for hardware test** (not performed here): flash with `pio run -t upload`, check animation smoothness at 24 FPS, idle hold, notification interrupt and return, navigation override. State clearly that this was not tested on hardware.
- [ ] **Step 6: Commit** `feat(dasai): idle dasai face behind flags`.
