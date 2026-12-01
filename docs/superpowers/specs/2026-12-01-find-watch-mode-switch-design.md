# Find Watch advances the display mode + buzzer (design)

Status: awaiting approval. Nothing built yet.

## Intent
Pressing "Find Watch" in the Chronos app advances the idle display to the next mode (dasai -> time -> weather -> forecast if enabled -> dasai ...) and sounds a passive buzzer on GPIO 1.

## Goals
- `chronos.setConfigurationCallback()` registered in `initBLE()`; on `CF_FIND` it only sets a `volatile bool` flag (the callback runs on the BLE task).
- `updateDisplay()` (loop task) consumes the flag: it advances with the existing `getNextEnabledFace()`, resets `lastModeSwitch`, sets `displayNeedsUpdate`, and triggers a beep.
- Ignored (no mode change, no beep) while a notification or navigation is showing.
- With `ENABLE_AUTO_DISPLAY_MODE 0` the chosen mode stays until the next press; with 1 the auto cycle continues from the new mode.
- Buzzer: passive, pin `BUZZER_PIN 1`, tone `BUZZER_FREQ_HZ 2000`, length `BUZZER_BEEP_MS 100` in `config.h`. Non-blocking: start tone, stop it from `loop()` after the duration.

## Non-goals
- No repeating ring, no stop event (Chronos sends one event only), no buzzer for notifications, no new flag to disable the buzzer.
- No change to the dasai clips or the notification/navigation priority.

## Approaches considered
1. Flag set in callback, handled in `updateDisplay()` (chosen): no race with the display state, reuses the cycle logic.
2. Change `currentMode` directly in the callback: BLE task races with the loop task.
3. Passive buzzer via blocking `tone()`+`delay()`: stalls `loop()` and the animation; rejected.

## My calls (not user-decided)
- Beep only when the mode change actually happens.
- Pressing again during a beep restarts it.
- Use the Arduino-ESP32 3.x LEDC tone API; builder confirms the exact call on the installed core.
- GPIO 1 is not a strapping pin on ESP32-C3.

## Left to builder
Exact function names, where the beep state lives (own small `buzzer.*` module vs inside `ble_handler`), docs/CLAUDE.md update.
