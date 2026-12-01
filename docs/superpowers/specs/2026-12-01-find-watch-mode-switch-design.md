# Find Watch mode switch + event buzzer (design)

Status: Find Watch part approved by user; event-tone extension (below) agreed in chat (nav = option A), tone values are my proposals.

## Intent
Pressing "Find Watch" in the Chronos app advances the idle display to the next mode (dasai -> time -> weather -> forecast if enabled -> dasai ...) and sounds a passive buzzer on GPIO 1.

## Event tones (extension)
Three tones, all via the same non-blocking buzzer, latest event replaces a running one:
- Manual mode change (Find Watch): 1 beep, `BUZZ_MODE` 2000 Hz / 100 ms. Automatic cycling (`ENABLE_AUTO_DISPLAY_MODE 1` timer) stays silent.
- Notification received: 2 beeps, `BUZZ_NOTIF` 2500 Hz, 100 ms each, 80 ms gap. Triggered from `onNotification()` via a flag (BLE task -> loop task), only when `ENABLE_NOTIFICATION_FACE`.
- Navigation: 1 beep, `BUZZ_NAV` 1200 Hz / 200 ms, when navigation becomes active and whenever `Navigation.iconCRC` changes while active (user chose "start + turn icon change"; not on distance/title/duration changes). Only when `ENABLE_NAVIGATION_FACE`. The loop detects it from the already cached `chronos.getNavigation()` in `updateDisplay()` (loop task, no flag needed).
- Tones are config constants in `config.h` (frequency, ms, repeat count).

## Goals
- `chronos.setConfigurationCallback()` registered in `initBLE()`; on `CF_FIND` it only sets a `volatile bool` flag (the callback runs on the BLE task).
- `updateDisplay()` (loop task) consumes the flag: it advances with the existing `getNextEnabledFace()`, resets `lastModeSwitch`, sets `displayNeedsUpdate`, and triggers a beep.
- Ignored (no mode change, no beep) while a notification or navigation is showing.
- With `ENABLE_AUTO_DISPLAY_MODE 0` the chosen mode stays until the next press; with 1 the auto cycle continues from the new mode.
- Buzzer: passive, pin `BUZZER_PIN 1`; tone patterns above. Non-blocking: a small `buzzer.*` module with `buzzerPlay(pattern)` and `buzzerUpdate(now)` called from `loop()`.

## Non-goals
- No repeating ring, no stop event (Chronos sends one event only), no repeating or looping patterns, no new flag to disable the buzzer.
- No change to the dasai clips or the notification/navigation priority.

## Approaches considered
1. Flag set in callback, handled in `updateDisplay()` (chosen): no race with the display state, reuses the cycle logic.
2. Change `currentMode` directly in the callback: BLE task races with the loop task.
3. Passive buzzer via blocking `tone()`+`delay()`: stalls `loop()` and the animation; rejected.

## My calls (not user-decided)
- Beep only when the mode change actually happens. Notification beep is independent of whether the notification face shows (e.g. during navigation notifications still display shorter).
- Pressing again during a beep restarts it.
- Use the Arduino-ESP32 3.x LEDC tone API; builder confirms the exact call on the installed core.
- GPIO 1 is not a strapping pin on ESP32-C3.

## Left to builder
Exact names and pattern struct, first-nav-packet handling (do not beep for the initial iconCRC of an already-running state twice), docs/CLAUDE.md update.
