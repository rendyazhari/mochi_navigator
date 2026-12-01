/*
 * Dasai frame codec - decodes delta+RLE frames (see tools/dasai/gen_dasai.py).
 * Token byte t: t < 0x80 = literal run of t+1 bytes XORed into the buffer;
 * t >= 0x80 = skip (t - 0x80) + 1 bytes. A frame ends after 1024 bytes.
 * Header-only and free of Arduino dependencies so it can be tested on the host.
 */

#ifndef DASAI_CODEC_H
#define DASAI_CODEC_H

#include <stdint.h>
#include <string.h>

#define DASAI_FRAME_BYTES 1024

#ifdef ARDUINO
#include <pgmspace.h>
#define DASAI_READ(p) pgm_read_byte(p)
#else
#define DASAI_READ(p) (*(p))
#endif

// Applies one frame to buf (cleared first for a keyframe); returns the pointer past this frame.
static inline const uint8_t* dasaiDecodeFrame(const uint8_t* src, uint8_t* buf, bool keyframe) {
  if (keyframe) memset(buf, 0, DASAI_FRAME_BYTES);
  int pos = 0;
  while (pos < DASAI_FRAME_BYTES) {
    uint8_t t = DASAI_READ(src++);
    if (t < 0x80) {
      int n = t + 1;
      while (n-- > 0 && pos < DASAI_FRAME_BYTES) buf[pos++] ^= DASAI_READ(src++);
    } else {
      pos += (t - 0x80) + 1;
    }
  }
  return src;
}

#endif // DASAI_CODEC_H
