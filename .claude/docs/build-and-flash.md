# Build, flash, test

## PlatformIO (local)
`pio` may not be on PATH; use `~/.platformio/penv/bin/pio`.
- Build: `pio run`
- Flash: `pio run -t upload`
- Serial monitor: `pio device monitor` (115200)

`platformio.ini` sets `src_dir = code` (sketch layout) and uses the pioarduino stable platform, which needs PlatformIO Core >= 6.2.0. If a build fails with `.ino.cpp: No such file` after config changes, delete `.pio/build` and rebuild. Libraries: Adafruit GFX, Adafruit SSD1306, ChronosESP32.

## Arduino CLI (what CI uses)
`cd code && arduino-cli compile --fqbn esp32:esp32:esp32c3:PartitionScheme=default code.ino`

## CI release
`.github/workflows/release.yml` builds with Arduino CLI on pushes to main/tags and publishes `code/compiled/firmware.bin` and a source zip as a release.

## Host tests (no board needed)
- `python3 tools/dasai/test_gen_dasai.py`
- `g++ -std=c++17 -o /tmp/t tools/dasai/test_codec.cpp && /tmp/t`
- `g++ -std=c++17 -o /tmp/tb tools/test_beep_logic.cpp && /tmp/tb`

There is no unit-test framework or linter for the firmware itself; the gate is a successful build for the flag combinations touched, plus on-device testing.
