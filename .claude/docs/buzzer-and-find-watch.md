# Find Watch and buzzer

## Find Watch
Pressing Find Watch in Chronos sends `CF_FIND` through `chronos.setConfigurationCallback`. `onConfiguration` (BLE task) sets `findWatchRequested`. `updateDisplay()` reads and clears it every call; only in the idle branch it steps to `getNextEnabledFace()` and beeps. During a notification or navigation the press is dropped. Automatic cycling never beeps.

## Tones (`config.h`)
| Event | Pattern |
|---|---|
| Manual mode change (Find Watch) | 1 beep, `BUZZ_MODE_FREQ` 2000 Hz, 100 ms |
| Notification received | 2 beeps, `BUZZ_NOTIF_FREQ` 2500 Hz, 100 ms each, 80 ms gap |
| Navigation start, or turn icon (`iconCRC`) change | 1 beep, `BUZZ_NAV_FREQ` 1200 Hz, 200 ms |

The latest request replaces a running pattern. Beeps respect `ENABLE_NOTIFICATION_FACE` and `ENABLE_NAVIGATION_FACE`.

## Implementation
`buzzer.cpp` (LEDC, pin `BUZZER_PIN` 1) + `buzzer_seq.h` (pure sequencer) + `nav_beep.h` (pure edge detector). `buzzerRequest()` is safe from BLE callbacks. `buzzerUpdate()` runs every `loop()`.

## Known limits
Chronos quiet hours are ignored; with `ENABLE_AUTO_DISPLAY_MODE 0` a Find Watch choice is lost after a notification or navigation ends; the double beep can merge into one long tone if the display redraws back to back at 100 kHz. Not tested on hardware.
