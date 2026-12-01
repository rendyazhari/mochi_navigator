/*
 * Buzzer sequencer - walks a pattern of (frequency, duration) steps against a clock.
 * Header-only and free of Arduino dependencies so it can be tested on the host.
 */

#ifndef BUZZER_SEQ_H
#define BUZZER_SEQ_H

#include <stdint.h>

struct BuzzStep {
  uint16_t freq;  // Hz, 0 = silent gap
  uint16_t ms;
};

struct BuzzPattern {
  const BuzzStep* steps;
  uint8_t count;
};

class BuzzSeq {
 public:
  // Starts (or restarts) a pattern; any running pattern is replaced.
  void start(const BuzzPattern* p, uint32_t now) {
    pattern = p;
    idx = 0;
    stepStart = now;
    active = p != nullptr && p->count > 0;
  }

  // Frequency to play now (0 = silent or finished). Time uses unsigned subtraction (rollover safe).
  uint16_t update(uint32_t now) {
    if (!active) return 0;
    while (now - stepStart >= pattern->steps[idx].ms) {
      stepStart += pattern->steps[idx].ms;
      if (++idx >= pattern->count) {
        active = false;
        return 0;
      }
    }
    return pattern->steps[idx].freq;
  }

  bool busy() const { return active; }

 private:
  const BuzzPattern* pattern = nullptr;
  uint8_t idx = 0;
  uint32_t stepStart = 0;
  bool active = false;
};

#endif // BUZZER_SEQ_H
