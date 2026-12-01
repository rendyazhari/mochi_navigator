---
paths:
  - "code/**"
---

# Firmware behaviour rules

- **Never block `loop()`.** Use `millis()` timers, not long `delay()`. Existing short `delay(1)`/`delay(50)` in `loop()` are deliberate pacing.
- **Time maths:** compare with unsigned subtraction (`now - last >= interval`) so `millis()` rollover is safe. Never compare absolute timestamps.
- **Threads:** ChronosESP32 callbacks (`onConnection`, `onNotification`, `onConfiguration`) run on the BLE task. They may only store data or set a `volatile` flag. Drawing, mode changes and buzzer output happen in `loop()`/`updateDisplay()`.
- **One owner per concern:** `display_manager.cpp` alone decides which face is shown; `display_*.cpp` only draw. Hardware output (buzzer, display) goes through its module, not raw pin calls elsewhere.
- **Display:** the manager clears the buffer, calls one face, then `display.display()`. A face must not call `display.display()` itself, and must not draw when it has nothing new if the manager throttles it.
- **Watchdog:** `loop()` must keep calling `esp_task_wdt_reset()`. Any new long operation must stay well under `WDT_TIMEOUT_MS`.
- **Flash/RAM:** app partition is 1,310,720 bytes. Check `pio run` output after adding data or features and keep headroom. Large constant data goes in `PROGMEM`/`const` arrays, not RAM.
- **I2C:** the OLED needs full frames over I2C; 100 kHz caps near 10 FPS. Changing `DASAI_I2C_CLOCK` or the pins (`Wire.begin(20, 21)` in `code.ino`) must be tested on hardware.
- **New face or flag:** add the `ENABLE_*` flag in `config.h`, add the mode to `DisplayMode`, and keep the old flow byte-for-byte reachable by flags (default behaviour must not change silently).
- **Done means:** `~/.platformio/penv/bin/pio run` succeeds for every flag combination you touched, and host tests pass (see `tools.md`). Hardware behaviour not tested on the device must be reported as untested.
