/*
 * Buzzer - passive buzzer on BUZZER_PIN, one tone pattern per event.
 */

#ifndef BUZZER_H
#define BUZZER_H

#include <Arduino.h>

enum BuzzEvent : uint8_t { BUZZ_NONE = 0, BUZZ_MODE, BUZZ_NOTIF, BUZZ_NAV };

void initBuzzer();
// Safe from any task (BLE callbacks): only stores the request; the latest one wins.
void buzzerRequest(BuzzEvent e);
// Call every loop(): starts a pending pattern and drives the pin.
void buzzerUpdate(uint32_t now);
// True while a pattern plays or a request is pending (loop should turn fast).
bool buzzerBusy();

#endif // BUZZER_H
