/*
 * Buzzer - non-blocking tone patterns on a passive buzzer (LEDC).
 */

#include "buzzer.h"
#include "buzzer_seq.h"
#include "config.h"

static const BuzzStep modeSteps[] = {{BUZZ_MODE_FREQ, BUZZ_MODE_MS}};
static const BuzzStep notifSteps[] = {
  {BUZZ_NOTIF_FREQ, BUZZ_NOTIF_MS}, {0, BUZZ_NOTIF_GAP_MS}, {BUZZ_NOTIF_FREQ, BUZZ_NOTIF_MS}};
static const BuzzStep navSteps[] = {{BUZZ_NAV_FREQ, BUZZ_NAV_MS}};

static const BuzzPattern modePattern = {modeSteps, 1};
static const BuzzPattern notifPattern = {notifSteps, 3};
static const BuzzPattern navPattern = {navSteps, 1};

static BuzzSeq seq;
static volatile BuzzEvent pending = BUZZ_NONE;
static uint16_t appliedFreq = 0;

void initBuzzer() {
  ledcAttach(BUZZER_PIN, 2000, 10);
  ledcWriteTone(BUZZER_PIN, 0);
}

void buzzerRequest(BuzzEvent e) {
  pending = e;
}

void buzzerUpdate(uint32_t now) {
  BuzzEvent e = pending;
  if (e != BUZZ_NONE) {
    pending = BUZZ_NONE;
    const BuzzPattern* p = e == BUZZ_MODE ? &modePattern : e == BUZZ_NOTIF ? &notifPattern : &navPattern;
    seq.start(p, now);
  }
  uint16_t freq = seq.update(now);
  if (freq != appliedFreq) {
    ledcWriteTone(BUZZER_PIN, freq);
    appliedFreq = freq;
  }
}

bool buzzerBusy() {
  return pending != BUZZ_NONE || seq.busy();
}
