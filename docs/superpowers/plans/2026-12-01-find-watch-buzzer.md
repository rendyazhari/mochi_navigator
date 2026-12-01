# Find Watch Mode Switch + Event Buzzer Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Chronos "Find Watch" advances the idle display one mode, and a passive buzzer on GPIO 1 plays distinct tones for manual mode change, incoming notification and navigation start/turn change.

**Architecture:** Host-testable pure logic (`buzzer_seq.h` tone sequencer, `nav_beep.h` navigation edge detector) plus a thin hardware layer (`buzzer.cpp`, LEDC). BLE callbacks (BLE task) only set volatile flags; `updateDisplay()`/`loop()` (loop task) act on them.

**Tech Stack:** Arduino-ESP32 core 4.x via pioarduino (LEDC `ledcAttach`/`ledcWriteTone`), ChronosESP32 (`setConfigurationCallback`, `CF_FIND`, `Navigation.iconCRC`), host `g++` for logic tests, PlatformIO build.

**Spec:** `docs/superpowers/specs/2026-12-01-find-watch-mode-switch-design.md`

## Global Constraints

- Branch off `dasai-idle` (work not merged yet): `git checkout -b find-watch-buzzer`.
- Passive buzzer on `BUZZER_PIN 1`. Tones (config constants, `config.h`): manual mode change 1 beep 2000 Hz / 100 ms; notification 2 beeps 2500 Hz, 100 ms each, 80 ms gap; navigation 1 beep 1200 Hz / 200 ms.
- Automatic mode cycling (`ENABLE_AUTO_DISPLAY_MODE 1` timer) is silent. Beeps respect `ENABLE_NOTIFICATION_FACE` / `ENABLE_NAVIGATION_FACE`.
- Navigation beeps only on: navigation becoming active, and `Navigation.iconCRC` changing while active. Not on distance/title/duration changes.
- Find Watch is ignored (no mode change, no beep) while a notification or navigation is showing; the flag is still cleared so it is not replayed later.
- Latest beep request replaces a running one. Buzzer never blocks `loop()`; tone ends silent.
- With `ENABLE_DASAI 0` and `ENABLE_AUTO_DISPLAY_MODE 1` and no events, behaviour matches today's.
- No new library, `platformio.ini` untouched, flash must stay < 1,310,720 bytes. Build: `~/.platformio/penv/bin/pio run`.

## Review Focus

- Find Watch during notification or navigation: no change, no beep, and not applied after it ends.
- Only one face enabled (no other face to go to): no change, no beep.
- Automatic cycling and mode changes caused by notification/navigation entry or exit: no mode-change beep.
- Navigation: exactly one beep at start, none on repeated updates with the same `iconCRC` (including the sentinel `0xFFFFFFFF`), one beep per icon change, another beep after stop then start.
- Overlapping requests: latest wins, tone always ends silent (no stuck tone), `millis()` rollover safe.

---

### Task 1: Pure beep logic (host-tested)

**Files:**
- Create: `code/buzzer_seq.h`, `code/nav_beep.h`, `tools/test_beep_logic.cpp`

**Interfaces:**
- Produces in `buzzer_seq.h` (no Arduino includes):
  - `struct BuzzStep { uint16_t freq; uint16_t ms; };` (`freq` 0 = silent gap)
  - `struct BuzzPattern { const BuzzStep* steps; uint8_t count; };`
  - `class BuzzSeq { public: void start(const BuzzPattern* p, uint32_t now); uint16_t update(uint32_t now); bool busy() const; };` `update` returns the current frequency (0 when silent or finished); elapsed time is computed by unsigned subtraction; a finished sequence has `busy()==false`.
- Produces in `nav_beep.h`: `struct NavBeepTracker { bool update(bool active, uint32_t iconCrc); };` returns true when a navigation beep is due: on inactive→active, and on `iconCrc` change while active. Inactive resets it.

- [ ] **Step 1: Branch** `git checkout -b find-watch-buzzer`.
- [ ] **Step 2: Write `tools/test_beep_logic.cpp`** (assert-based, includes `../code/buzzer_seq.h`, `../code/nav_beep.h`). Tests:
  - `idle_is_silent`: fresh `BuzzSeq`, `update(500)==0`, `!busy()`.
  - `single_beep`: pattern `{{2000,100}}` started at 1000: `update(1000)==2000`, `update(1099)==2000`, `update(1100)==0`, `!busy()` after.
  - `double_beep_with_gap`: `{{2500,100},{0,80},{2500,100}}` started at t: `t`→2500, `t+100`→0, `t+179`→0, `t+180`→2500, `t+280`→0 and `!busy()`.
  - `restart_replaces`: start A (2000/100) at 0, at 50 start B (1200/200): `update(50)==1200`, `update(249)==1200`, `update(250)==0`.
  - `rollover`: start at `0xFFFFFF9C` (100 before wrap) with `{{2000,100},{0,50}}`: `update(0xFFFFFFFF)==2000`, `update(0)==0` (100 elapsed).
  - nav tracker: `update(true,5)==true`, `update(true,5)==false`, `update(true,6)==true`, `update(false,6)==false`, `update(true,6)==true` (restart beeps again); sentinel: `update(true,0xFFFFFFFF)` then again → second is false.
- [ ] **Step 3: Run** `g++ -std=c++17 -Wall -o /tmp/test_beep tools/test_beep_logic.cpp && /tmp/test_beep` — Expected: FAIL (headers missing).
- [ ] **Step 4: Implement both headers** per the interfaces.
- [ ] **Step 5: Re-run** — Expected: prints `beep logic ok`, exit 0.
- [ ] **Step 6: Commit** `feat(buzzer): pure sequencer and nav beep tracker`.

### Task 2: Buzzer hardware layer and loop wiring

**Files:**
- Create: `code/buzzer.h`, `code/buzzer.cpp`
- Modify: `code/config.h`, `code/code.ino`

**Interfaces:**
- Consumes: `BuzzSeq`, `BuzzPattern`, `BuzzStep`.
- Produces in `buzzer.h`:
  - `enum BuzzEvent : uint8_t { BUZZ_NONE = 0, BUZZ_MODE, BUZZ_NOTIF, BUZZ_NAV };`
  - `void initBuzzer();` attaches `BUZZER_PIN` with LEDC and ensures silence.
  - `void buzzerRequest(BuzzEvent e);` safe from any task: only stores a `volatile BuzzEvent` (latest wins).
  - `void buzzerUpdate(uint32_t now);` call every `loop()`: consumes a pending request (starts its pattern), then applies the sequencer frequency with `ledcWriteTone(BUZZER_PIN, freq)` only when it changed.
  - `bool buzzerBusy();` true while a pattern is playing or a request is pending.
- `config.h` additions: `BUZZER_PIN 1`; `BUZZ_MODE_FREQ 2000`, `BUZZ_MODE_MS 100`; `BUZZ_NOTIF_FREQ 2500`, `BUZZ_NOTIF_MS 100`, `BUZZ_NOTIF_GAP_MS 80`; `BUZZ_NAV_FREQ 1200`, `BUZZ_NAV_MS 200`. Patterns are built from these in `buzzer.cpp`.
- `code.ino`: call `initBuzzer()` in `setup()` (before `initBLE()`), `buzzerUpdate(millis())` in `loop()` before `updateDisplay()`, and change the final delay to `delay(((ENABLE_DASAI && currentMode == MODE_EYE && dasaiPlaying()) || buzzerBusy()) ? 1 : 50)`.

- [ ] **Step 1: Add the config constants**, build (`pio run`), Expected: SUCCESS (nothing uses them yet).
- [ ] **Step 2: Implement `buzzer.h/.cpp`** per the interfaces. Check the exact LEDC calls against the installed core header `~/.platformio/packages/framework-arduinoespressif32/cores/esp32/esp32-hal-ledc.h` (`ledcAttach(pin, freq, resolution)`, `ledcWriteTone(pin, freq)`); a 0 frequency must silence the pin.
- [ ] **Step 3: Wire `code.ino`** as listed.
- [ ] **Step 4: Build** `pio run` — Expected: SUCCESS; note flash %.
- [ ] **Step 5: Commit** `feat(buzzer): LEDC buzzer layer`.

### Task 3: Events: Find Watch, notification, navigation

**Files:**
- Modify: `code/ble_handler.cpp`, `code/ble_handler.h`, `code/display_manager.cpp`, `code/display_manager.h`, `CLAUDE.md`

**Interfaces:**
- Consumes: `buzzerRequest`, `BuzzEvent`, `NavBeepTracker`, `getNextEnabledFace()` (existing static in `display_manager.cpp`).
- Produces: `extern volatile bool findWatchRequested;` declared in `display_manager.h`, defined in `display_manager.cpp`; `void onConfiguration(Config cfg, uint32_t a, uint32_t b);` in `ble_handler.*`.

Changes:
- `initBLE()`: `chronos.setConfigurationCallback(onConfiguration);`. `onConfiguration` sets `findWatchRequested = true` when `cfg == CF_FIND`, nothing else.
- `onNotification()`: add `if (ENABLE_NOTIFICATION_FACE) buzzerRequest(BUZZ_NOTIF);` (existing lines unchanged).
- `updateDisplay()`:
  - At the top read-and-clear the flag: `bool findReq = findWatchRequested; findWatchRequested = false;`.
  - After the navigation cache refresh, with a `static NavBeepTracker navBeep;`: `bool navOn = ENABLE_NAVIGATION_FACE && chronos.isConnected() && nav.active; if (navBeep.update(navOn, nav.iconCRC)) buzzerRequest(BUZZ_NAV);`.
  - In the idle branch (Priority 3, existing `else`): if `findReq`, compute `DisplayMode next = getNextEnabledFace(currentMode)`; when `next != currentMode`, set `currentMode = next; modeChanged = true; lastModeSwitch = currentTime; displayNeedsUpdate = true; buzzerRequest(BUZZ_MODE);`. In the notification/navigation branches `findReq` is simply dropped.
- Existing automatic switching code is untouched, so it stays silent.

- [ ] **Step 1: Implement the three changes** above.
- [ ] **Step 2: Build matrix** `(ENABLE_DASAI, ENABLE_AUTO_DISPLAY_MODE)` = (1,0), (0,0), (1,1), (0,1) with `pio run`; Expected: all SUCCESS, restore `config.h` defaults (1,0) afterwards.
- [ ] **Step 3: Regression read of the diff:** confirm without any event (no Find Watch, no notification, no navigation) every added line is inert: flag stays false, tracker never fires, buzzer stays silent. Report any hunk that is not.
- [ ] **Step 4: Host tests still pass:** `python3 tools/dasai/test_gen_dasai.py`, `g++ ... tools/dasai/test_codec.cpp`, `g++ ... tools/test_beep_logic.cpp`.
- [ ] **Step 5: Update `CLAUDE.md`:** new modules (`buzzer.*`, `buzzer_seq.h`, `nav_beep.h`), Find Watch behaviour, tone table location in `config.h`, host test command.
- [ ] **Step 6: Hand-off for hardware test** (not done here): Find Watch from Chronos, notification, navigation start and a turn change; confirm distinct tones and that BLE still connects. State plainly it is untested on hardware.
- [ ] **Step 7: Commit** `feat: find watch mode switch and event buzzer`.
