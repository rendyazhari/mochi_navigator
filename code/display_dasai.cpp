/*
 * Display Dasai - holds the idle expression, then plays a reaction clip, repeat.
 * Frames are delta+RLE decoded one at a time into a 1 KB buffer.
 */

#include "display_dasai.h"
#include "dasai_codec.h"
#include "dasai_frames.h"
#include "config.h"

#define DASAI_FRAME_INTERVAL_MS (1000 / DASAI_FPS)

enum DasaiState { DASAI_HOLD, DASAI_PLAYING };

static uint8_t frameBuf[DASAI_FRAME_BYTES];
static DasaiState state = DASAI_HOLD;
static const uint8_t* cursor = nullptr;
static uint16_t framesLeft = 0;  // frames of the current clip not yet decoded
static bool nextIsKeyframe = true;
static unsigned long lastTick = 0;

static void showIdle(unsigned long now) {
  dasaiDecodeFrame(DASAI_DATA + DASAI_CLIPS[DASAI_IDLE_CLIP].offset, frameBuf, true);
  state = DASAI_HOLD;
  lastTick = now;
}

static void startClip(uint8_t id, unsigned long now) {
  cursor = DASAI_DATA + DASAI_CLIPS[id].offset;
  framesLeft = DASAI_CLIPS[id].frames;
  nextIsKeyframe = true;
  state = DASAI_PLAYING;
  lastTick = now - DASAI_FRAME_INTERVAL_MS; // first frame is due immediately
}

static int reactionCount() {
  int n = 0;
  for (int i = 0; i < DASAI_CLIP_COUNT; i++) if (DASAI_CLIPS[i].role == DASAI_ROLE_REACTION) n++;
  return n;
}

static int pickReaction() {
  int k = esp_random() % reactionCount();
  for (int i = 0; i < DASAI_CLIP_COUNT; i++) {
    if (DASAI_CLIPS[i].role != DASAI_ROLE_REACTION) continue;
    if (k-- == 0) return i;
  }
  return -1;
}

void initDasai() {
  showIdle(millis());
}

bool dasaiUpdate(unsigned long now) {
  if (state == DASAI_HOLD) {
    if (now - lastTick < DASAI_IDLE_DELAY_MS) return false;
    if (reactionCount() == 0) { lastTick = now; return false; }
    startClip(pickReaction(), now);
  }
  if (now - lastTick < DASAI_FRAME_INTERVAL_MS) return false;
  lastTick = now; // one frame per call: never fast-forward after a stall
  if (framesLeft == 0) { showIdle(now); return true; }
  cursor = dasaiDecodeFrame(cursor, frameBuf, nextIsKeyframe);
  nextIsKeyframe = false;
  framesLeft--;
  return true;
}

void displayDasai() {
  display.drawBitmap(0, 0, frameBuf, 128, 64, SSD1306_WHITE);
}

bool dasaiPlaying() {
  return state == DASAI_PLAYING;
}

bool dasaiTrigger(uint8_t clipId) {
  if (state != DASAI_HOLD || clipId >= DASAI_CLIP_COUNT) return false;
  if (DASAI_CLIPS[clipId].role != DASAI_ROLE_REACTION) return false;
  startClip(clipId, millis());
  return true;
}
