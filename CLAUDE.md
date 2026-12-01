# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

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

Supporting modules:
- `notification_queue.*`: fixed-size queue (`MAX_NOTIFICATIONS`) fed by BLE callbacks, drained by the display manager.
- `weather_cache.*`: keeps the last weather for `CACHE_MAX_AGE` so the weather face still works after BLE disconnects.
- `ble_handler.*`: registers Chronos callbacks (connection, notification, etc.).
- `nav_icons.h`: navigation arrow bitmaps. Weather icons are pixel art inside `display_weather.cpp`, keyed on Chronos icon codes 0-9, with day/night chosen from the RTC hour.

## Gotchas

- `config.h` defines `SDA_PIN 9` / `SCL_PIN 8` (README wiring), but `setup()` in `code.ino` actually calls `Wire.begin(20, 21)`. The pin macros are unused. Check which is right for the board before changing I2C wiring.
- `ENABLE_FORECAST_FACE` is currently 0, so the forecast face is off by default despite README describing it.
- README timing numbers mirror `config.h`; update both if you change durations.
