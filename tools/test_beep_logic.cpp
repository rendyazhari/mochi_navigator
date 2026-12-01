#include <cassert>
#include <cstdint>
#include <cstdio>
#include "../code/buzzer_seq.h"
#include "../code/nav_beep.h"

static void idle_is_silent() {
  BuzzSeq s;
  assert(s.update(500) == 0 && !s.busy());
}

static void single_beep() {
  static const BuzzStep st[] = {{2000, 100}};
  BuzzPattern p = {st, 1};
  BuzzSeq s;
  s.start(&p, 1000);
  assert(s.update(1000) == 2000);
  assert(s.update(1099) == 2000);
  assert(s.update(1100) == 0);
  assert(!s.busy());
}

static void double_beep_with_gap() {
  static const BuzzStep st[] = {{2500, 100}, {0, 80}, {2500, 100}};
  BuzzPattern p = {st, 3};
  BuzzSeq s;
  uint32_t t = 5000;
  s.start(&p, t);
  assert(s.update(t) == 2500);
  assert(s.update(t + 100) == 0);
  assert(s.update(t + 179) == 0);
  assert(s.update(t + 180) == 2500);
  assert(s.update(t + 280) == 0 && !s.busy());
}

static void restart_replaces() {
  static const BuzzStep a[] = {{2000, 100}}, b[] = {{1200, 200}};
  BuzzPattern pa = {a, 1}, pb = {b, 1};
  BuzzSeq s;
  s.start(&pa, 0);
  s.start(&pb, 50);
  assert(s.update(50) == 1200);
  assert(s.update(249) == 1200);
  assert(s.update(250) == 0);
}

static void rollover() {
  static const BuzzStep st[] = {{2000, 100}, {0, 50}};
  BuzzPattern p = {st, 2};
  BuzzSeq s;
  s.start(&p, 0xFFFFFF9Cu);
  assert(s.update(0xFFFFFFFFu) == 2000);
  assert(s.update(0) == 0);  // 100 ms elapsed across the wrap
}

static void nav_tracker() {
  NavBeepTracker n;
  assert(n.update(true, 5));
  assert(!n.update(true, 5));
  assert(n.update(true, 6));
  assert(!n.update(false, 6));
  assert(n.update(true, 6));  // stop then start beeps again
  NavBeepTracker m;
  assert(m.update(true, 0xFFFFFFFFu));
  assert(!m.update(true, 0xFFFFFFFFu));
}

int main() {
  idle_is_silent(); single_beep(); double_beep_with_gap();
  restart_replaces(); rollover(); nav_tracker();
  puts("beep logic ok");
  return 0;
}
