# Architecture

InfoView is ESP32-C3 Arduino firmware for a 128x64 SSD1306 OLED. It pairs over BLE with the Chronos Android app (ChronosESP32 library, device name `InfoView`).

## Control flow
`code/code.ino` owns the globals `display`, `chronos`, `rtc`. `setup()` initialises the watchdog, I2C, display and the modules (`initBuzzer`, `initDisplayManager`, `initNotificationQueue`, `initWeatherCache`, `initBLE`). `loop()` feeds the watchdog, runs `chronos.loop()`, refreshes the weather cache when Chronos data changes, runs `buzzerUpdate()`, then `updateDisplay()`, with a short `delay` (1 ms while a dasai clip or beep is active, otherwise 50 ms).

## Display modes
`display_manager.cpp` is the state machine (`DisplayMode`: TIME, WEATHER, FORECAST, NOTIFICATION, NAVIGATION, EYE). Priority:
1. Notification (interrupts everything).
2. Navigation (overrides the idle faces while active).
3. Idle faces: with `ENABLE_AUTO_DISPLAY_MODE 1` they cycle TIME -> WEATHER -> FORECAST -> idle face with the `MODE_*_DURATION` timings; with 0 only the idle face shows. Faces are skipped when their `ENABLE_*_FACE` flag is 0 or data is missing.

`MODE_EYE` is the idle-face slot: `ENABLE_DASAI 1` draws the dasai animation, `0` draws `display_eye`. Each `display_*.cpp` only draws its face.

## Modules
| Module | Role |
|---|---|
| `display_manager.*` | picks the face, redraw cadence, Find Watch handling |
| `display_time/weather/forecast/notification/navigation/eye/dasai.*` | one face each |
| `notification_queue.*` | fixed-size queue (`MAX_NOTIFICATIONS`) |
| `weather_cache.*` | last weather kept `CACHE_MAX_AGE` |
| `ble_handler.*` | Chronos callbacks (connection, notification, configuration) |
| `buzzer.*`, `buzzer_seq.h`, `nav_beep.h` | passive buzzer tones |
| `dasai_codec.h`, `dasai_frames.h` | dasai frame decoder and generated clip data |
| `nav_icons.h` | navigation arrow bitmaps |

## Threads
BLE callbacks run on the BLE task and only set flags (`findWatchRequested`, `buzzerRequest`). `loop()` consumes them.

## Configuration
All tunables and flags are `#define`s in `code/config.h`: face enables, durations, notification limits, watchdog, dasai (`ENABLE_DASAI`, `ENABLE_AUTO_DISPLAY_MODE`, `DASAI_FPS`, `DASAI_IDLE_DELAY_MS`, `DASAI_I2C_CLOCK`), buzzer pin and tones.
