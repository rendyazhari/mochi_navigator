/*
 * Display Dasai - Mochi-dasai style animated face (clips from dasai_frames.h)
 */

#ifndef DISPLAY_DASAI_H
#define DISPLAY_DASAI_H

#include <Arduino.h>
#include <Adafruit_SSD1306.h>

extern Adafruit_SSD1306 display;

void initDasai();
// Advances the state machine; true when the frame buffer changed and needs a redraw.
bool dasaiUpdate(unsigned long now);
void displayDasai();
// Starts reaction clip clipId. Ignored (false) unless holding idle and clipId is a valid reaction.
bool dasaiTrigger(uint8_t clipId);
// True while a clip plays (the main loop only needs short turns then).
bool dasaiPlaying();

#endif // DISPLAY_DASAI_H
