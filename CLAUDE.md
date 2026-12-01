# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Coding rules are in `.claude/rules/` (loaded automatically); project docs are in `.claude/docs/` (start at `.claude/docs/README.md`). Past design specs and plans are in `docs/superpowers/`.

## Project

InfoView: ESP32-C3 firmware (Arduino framework) for a 128x64 SSD1306 OLED. It pairs over BLE with the Chronos Android app (via the `ChronosESP32` library, device name `InfoView`) and shows time, weather, forecast, notifications, navigation and an eye animation. No tests and no linter exist; verification is a successful build plus flashing to hardware.

## Build / flash

All sources live flat in `code/` (Arduino sketch layout, entry point `code/code.ino`). `platformio.ini` sets `src_dir = code` so PlatformIO compiles it.

- PlatformIO (`pio` may not be on PATH; use `~/.platformio/penv/bin/pio`):
  - Build: `pio run`
  - Flash: `pio run -t upload`
  - Serial monitor: `pio device monitor` (115200)
  - Env uses the pioarduino stable platform, which needs PlatformIO Core >= 6.2.0. If you see `.ino.cpp: No such file` after config changes, delete `.pio/build` and rebuild.
- Arduino CLI (what CI uses): `cd code && arduino-cli compile --fqbn esp32:esp32:esp32c3:PartitionScheme=default code.ino`
- CI (`.github/workflows/release.yml`) builds with Arduino CLI on push to main/tags and publishes `code/compiled/firmware.bin` plus a source zip as a release. `code/compiled/` is the CI output directory.

## Architecture

`code.ino` owns the three global objects (`display`, `chronos`, `rtc`) that every module declares `extern`. `loop()` feeds the watchdog, calls `chronos.loop()`, refreshes the weather cache when Chronos data changes, then calls `updateDisplay()` with a 50ms delay.

`display_manager.cpp` is the central state machine (`DisplayMode` enum, `currentMode`, `lastModeSwitch`). It decides which face renders:
- Navigation overrides everything while active; notifications interrupt the cycle (shorter duration during navigation).
- Otherwise it cycles TIME → WEATHER → FORECAST → EYE using the `MODE_*_DURATION` values in `config.h`. Faces are skipped when their `ENABLE_*_FACE` flag is 0 or their data is missing (weather needs current or cached data; forecast needs >= 2 entries).
- Each `display_*.cpp` module only draws its face; it does not decide when it is shown.

Idle face flags in `config.h`: `ENABLE_DASAI` (1 = dasai animation, 0 = `display_eye`) and `ENABLE_AUTO_DISPLAY_MODE` (1 = rotate faces as above, 0 = idle shows only the dasai/eye face). `MODE_EYE` is the idle-face slot for both. With `ENABLE_DASAI 0` and `ENABLE_AUTO_DISPLAY_MODE 1` the old flow is unchanged apart from the buzzer and Find Watch additions. `DASAI_FPS` and `DASAI_IDLE_DELAY_MS` tune playback; `dasaiTrigger(clipId)` is the unwired hook for a future button.

Dasai clips: `tools/dasai/clips.json` lists clips (frame ranges over the source frames in `/Users/rendy/Downloads/hinhdongesp32/frames`, one `idle` clip plus any number of `reaction` clips). Regenerate `code/dasai_frames.h` (committed, delta+RLE, ~97 KB) with `python3 tools/dasai/gen_dasai.py --frames <frames dir> --manifest tools/dasai/clips.json --out code/dasai_frames.h`; `... suggest --frames <dir>` lists neutral-face runs to split on. Tests: `python3 tools/dasai/test_gen_dasai.py` and `g++ -std=c++17 -o /tmp/t tools/dasai/test_codec.cpp && /tmp/t`. Dasai raises the I2C clock to 400 kHz (`DASAI_I2C_CLOCK`) and uses `delay(1)` in `loop()` while shown, because 100 kHz caps at ~10 FPS.

Find Watch and buzzer: the Chronos Find Watch button (`CF_FIND` via `setConfigurationCallback`) sets `findWatchRequested` on the BLE task; `updateDisplay()` consumes it in the idle branch and steps to `getNextEnabledFace()` (manual, beeps; the timed auto-cycle is silent; ignored during notification/navigation). `buzzer.*` drives a passive buzzer on `BUZZER_PIN` (see `config.h`) via LEDC with three tone patterns set in `config.h` (`BUZZ_MODE_*` manual mode change, `BUZZ_NOTIF_*` notification from `onNotification()`, `BUZZ_NAV_*` navigation start or `iconCRC` change via `nav_beep.h`). `buzzerRequest()` is safe from BLE callbacks (volatile, latest wins); `buzzer_seq.h` and `nav_beep.h` are pure and host-tested: `g++ -std=c++17 -o /tmp/tb tools/test_beep_logic.cpp && /tmp/tb`. `loop()` uses `delay(1)` while the buzzer or a dasai clip is active.

Supporting modules:
- `notification_queue.*`: fixed-size queue (`MAX_NOTIFICATIONS`) fed by BLE callbacks, drained by the display manager.
- `weather_cache.*`: keeps the last weather for `CACHE_MAX_AGE` so the weather face still works after BLE disconnects.
- `ble_handler.*`: registers Chronos callbacks (connection, notification, etc.).
- `nav_icons.h`: navigation arrow bitmaps. Weather icons are pixel art inside `display_weather.cpp`, keyed on Chronos icon codes 0-9, with day/night chosen from the RTC hour.

## Gotchas

- `config.h` defines `SDA_PIN 9` / `SCL_PIN 8` (README wiring), but `setup()` in `code.ino` actually calls `Wire.begin(20, 21)`. The pin macros are unused. Check which is right for the board before changing I2C wiring.
- `ENABLE_FORECAST_FACE` is currently 0, so the forecast face is off by default despite README describing it.
- README timing numbers mirror `config.h`; update both if you change durations.
