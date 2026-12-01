/*
 * Navigation beep tracker - true when a beep is due: navigation just became
 * active, or the turn icon (iconCRC) changed while active.
 * Header-only, no Arduino dependencies (host-testable).
 */

#ifndef NAV_BEEP_H
#define NAV_BEEP_H

#include <stdint.h>

struct NavBeepTracker {
  bool wasActive = false;
  uint32_t lastCrc = 0;

  bool update(bool active, uint32_t iconCrc) {
    bool beep = active && (!wasActive || iconCrc != lastCrc);
    wasActive = active;
    if (active) lastCrc = iconCrc;
    return beep;
  }
};

#endif // NAV_BEEP_H
