# Hardware

- **Board:** ESP32-C3 Super Mini (PlatformIO board `esp32-c3-devkitm-1`), CPU set to 80 MHz in `setup()`.
- **Display:** 0.96" SSD1306 OLED, 128x64, I2C address `0x3C`.
- **I2C pins:** README wiring lists SDA GPIO 9 / SCL GPIO 8 (`SDA_PIN`/`SCL_PIN` in `config.h`), but `setup()` actually calls `Wire.begin(20, 21)`, and the macros are unused. Verify the real wiring before changing either.
- **I2C clock:** 100 kHz normally; `DASAI_I2C_CLOCK` (400 kHz) when `ENABLE_DASAI` is 1, needed for 24 FPS full frames.
- **Buzzer:** passive buzzer on `BUZZER_PIN` (currently GPIO 2 in `config.h`), driven by LEDC tone. GPIO 2 is a strapping pin on the ESP32-C3 (keep the buzzer from pulling it low at boot). Whether a transistor driver is needed is not verified.
- **Power:** USB.
- **Phone side:** Chronos app (Android), BLE.
