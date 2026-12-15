// Noise tests: a knob or CV that is held still but wobbles a little (electrical
// noise) must not change anything, and a real move must still get through.
#include <cstdio>
#include <cmath>
#include "marbles/euclid/control_surface.h"
#include "marbles/euclid/length_control.h"
#include "marbles/euclid/fill_cv.h"
using namespace marbles::euclid;

static unsigned seed = 12345;
static float Noise() {
  seed = seed * 1664525u + 1013904223u;
  return ((seed >> 8) * (1.0f / 16777216.0f)) * 2.0f - 1.0f;
}
static long checks = 0, failures = 0;
#define CHECK(c, ...) do { ++checks; if (!(c)) { ++failures; if (failures < 20) { printf("FAIL: " __VA_ARGS__); printf("\n"); } } } while (0)
static float Clip(float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }

int main() {
  // Channel knobs: steady under +-0.002 of noise (0.2 of a gate-percent step) on every position, every page.
  for (int page = 0; page < 8; ++page) {
    for (int p = 0; p <= 100; ++p) {
      EuclidChannel ch[kNumChannels];
      ControlSurface cs;
      cs.Init(ch);
      float k[6];
      bool b[8] = {false};
      // Hold the button for the page (the swing/fill pages etc. are reached
      // by buttons; this test simply checks the default page and the others
      // that are reachable by index 0..7 buttons).
      if (page > 0) b[page] = true;
      uint32_t t = 0;
      const float target = p / 100.0f;
      for (int i = 0; i <= 200; ++i) {
        for (int c = 0; c < 6; ++c) k[c] = target * i / 200.0f;
        cs.Update(k, b, t += 1);
      }
      for (int c = 0; c < 6; ++c) ch[c].Refresh();
      int h = ch[0].hits(), st = ch[0].steps(), ro = ch[0].rotation();
      int g = ch[0].gate_pct(), pr = ch[0].probability_pct(), sw = ch[0].swing_pct();
      // A knob that rests right on the edge between two values may settle
      // once; after that it must not change again.
      int settles = 0;
      for (int i = 0; i < 4000; ++i) {
        for (int c = 0; c < 6; ++c) k[c] = Clip(target + 0.002f * Noise());
        cs.Update(k, b, t += 1);
        for (int c = 0; c < 6; ++c) ch[c].Refresh();
        const bool same = ch[0].hits() == h && ch[0].steps() == st &&
            ch[0].rotation() == ro && ch[0].gate_pct() == g &&
            ch[0].probability_pct() == pr && ch[0].swing_pct() == sw;
        if (!same) {
          ++settles;
          h = ch[0].hits(); st = ch[0].steps(); ro = ch[0].rotation();
          g = ch[0].gate_pct(); pr = ch[0].probability_pct(); sw = ch[0].swing_pct();
        }
      }
      CHECK(settles <= 1, "knob noise kept changing a value (page %d, pos %d): %d", page, p, settles);
    }
  }

  // Tempo knob: no updates once settled, for noise up to +-0.006; and a slow
  // real turn still ends within one step of the true position.
  for (int p = 0; p <= 1000; p += 7) {
    LengthControl lc;
    const float target = p / 1000.0f;
    for (int i = 0; i <= 200; ++i) lc.Update(target * i / 200.0f, false, false);
    int updates = 0;
    for (int i = 0; i < 20000; ++i) {
      LengthOutput o = lc.Update(Clip(target + 0.006f * Noise()), false, false);
      if (i >= 2000 && o.tempo_changed) ++updates;
    }
    CHECK(updates <= 1, "tempo kept updating at pos %d: %d", p, updates);
  }
  {
    // A fast and a slow turn both arrive.
    LengthControl lc;
    lc.Update(0.1f, false, false);
    LengthOutput o = lc.Update(0.8f, false, false);
    o = lc.Update(0.8f, false, false);
    float bpm = 0;
    LengthControl l2;
    for (int i = 0; i <= 2000; ++i) {
      o = l2.Update(0.2f + 0.6f * i / 2000.0f, false, false);
      if (o.tempo_changed) bpm = o.bpm;
    }
    const float want = TempoBpm(0.8f);
    CHECK(std::fabs(bpm - want) / want < 0.02f, "slow turn ended at %.2f, want %.2f", bpm, want);
    bpm = 0;
    LengthControl l3;
    l3.Update(0.3f, false, false);
    o = l3.Update(0.9f, false, false);
    CHECK(o.tempo_changed && std::fabs(o.bpm - TempoBpm(0.9f)) < 0.01f, "jump not immediate");
  }

  // Fill CV: steady with +-10 mV (0.002 of 5 V) of noise at every level.
  for (int depth = 20; depth <= 100; depth += 40) {
    for (int steps = 4; steps <= 16; steps += 4) {
      for (int v = -100; v <= 100; ++v) {
        FillCv f;
        const float cv = v / 100.0f;
        int last = f.Process(cv, depth, steps);
        int flips = 0;
        for (int i = 0; i < 4000; ++i) {
          int r = f.Process(cv + 0.002f * Noise(), depth, steps);
          if (r != last) { ++flips; last = r; }
        }
        CHECK(flips <= 1, "fill flickered (%d flips) depth %d steps %d cv %.2f", flips, depth, steps, cv);
      }
    }
  }

  printf("%ld checks, %ld failures\n", checks, failures);
  if (failures) { printf("NOISE TESTS FAILED\n"); return 1; }
  printf("ALL NOISE TESTS PASSED\n");
  return 0;
}
