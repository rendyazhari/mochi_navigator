#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include "../../code/dasai_codec.h"

static void skips(std::vector<uint8_t>& v, int total) {
  while (total > 0) { int n = total > 128 ? 128 : total; v.push_back(0x80 + n - 1); total -= n; }
}

static void keyframe_literal_and_skip() {
  std::vector<uint8_t> src = {0x01, 0xAA, 0xBB};
  skips(src, 1022);
  uint8_t buf[DASAI_FRAME_BYTES];
  memset(buf, 0x55, sizeof buf);
  const uint8_t* end = dasaiDecodeFrame(src.data(), buf, true);
  assert(buf[0] == 0xAA && buf[1] == 0xBB);
  for (int i = 2; i < DASAI_FRAME_BYTES; i++) assert(buf[i] == 0);
  assert(end == src.data() + src.size());
  assert(src.size() == 11);
}

static void delta_frame_xors() {
  std::vector<uint8_t> key;
  for (int i = 0; i < 8; i++) { key.push_back(127); key.insert(key.end(), 128, 0x0F); }
  std::vector<uint8_t> delta = {0x01, 0xFF, 0x00};
  // literal {0xFF,0x00} xor -> buf[0]=0x0F^0xFF=0xF0, buf[1]=0x0F^0x00=0x0F
  delta[2] = 0x00;
  skips(delta, 1022);
  uint8_t buf[DASAI_FRAME_BYTES];
  const uint8_t* p = dasaiDecodeFrame(key.data(), buf, true);
  assert(p == key.data() + key.size());
  dasaiDecodeFrame(delta.data(), buf, false);
  assert(buf[0] == 0xF0 && buf[1] == 0x0F && buf[2] == 0x0F);
}

static void keyframe_clears_old_buffer() {
  std::vector<uint8_t> src;
  skips(src, 1024);
  uint8_t buf[DASAI_FRAME_BYTES];
  memset(buf, 0xFF, sizeof buf);
  dasaiDecodeFrame(src.data(), buf, true);
  for (int i = 0; i < DASAI_FRAME_BYTES; i++) assert(buf[i] == 0);
}

int main() {
  keyframe_literal_and_skip();
  delta_frame_xors();
  keyframe_clears_old_buffer();
  puts("codec ok");
  return 0;
}
