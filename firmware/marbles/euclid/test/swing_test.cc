// PC tests for swing: the delay engine, the swing page on the TAP button, how
// it is saved, and that it leaves tap tempo and old saved settings alone.

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <vector>

#include "marbles/euclid/clock_manager.h"
#include "marbles/euclid/control_surface.h"
#include "marbles/euclid/euclid_channel.h"
#include "marbles/euclid/gate_engine.h"
#include "marbles/euclid/gate_length.h"
#include "marbles/euclid/knob_maps.h"
#include "marbles/euclid/settings_record.h"
#include "marbles/euclid/swing.h"
#include "marbles/euclid/tap_tempo.h"

using namespace marbles::euclid;

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond, ...)                              \
  do {                                                \
    ++g_checks;                                       \
    if (!(cond)) {                                    \
      ++g_failures;                                   \
      if (g_failures <= 40) {                         \
        printf("FAIL %s:%d: ", __FILE__, __LINE__);   \
        printf(__VA_ARGS__);                          \
        printf("\n");                                 \
      }                                               \
    }                                                 \
  } while (0)

struct TRng {
  uint32_t s;
  explicit TRng(uint32_t seed) : s(seed ? seed : 1) {}
  uint32_t Next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
  int Range(int lo, int hi) { return lo + static_cast<int>(Next() % (hi - lo + 1)); }
};

static float Raw(float p) {
  return kKnobMargin + p * (1.0f - 2.0f * kKnobMargin);
}

// ------------------------------------------------------------ delay amounts

static void TestDelaySamples() {
  CHECK(SwingDelay::DelaySamples(0, 3200.0f) == 0, "no swing, no delay");
  CHECK(SwingDelay::DelaySamples(100, 3200.0f) == 1600, "full swing is half a step");
  CHECK(SwingDelay::DelaySamples(50, 3200.0f) == 800, "half swing is a quarter step");
  CHECK(SwingDelay::DelaySamples(-5, 3200.0f) == 0, "negative counts as none");
  CHECK(SwingDelay::DelaySamples(250, 3200.0f) == 1600, "above 100 counts as 100");
  CHECK(SwingDelay::DelaySamples(50, 0.0f) == 0, "no interval, no delay");
  float last = 0.0f;
  for (int s = 0; s <= 100; ++s) {
    const float d = static_cast<float>(SwingDelay::DelaySamples(s, 4000.0f));
    CHECK(d >= last, "delay never shrinks as swing grows");
    CHECK(d <= 2000.0f, "delay never more than half a step");
    last = d;
  }
}

// ----------------------------------------------------------- scheduling logic

// One sample, in the order the firmware does it: Schedule (when a step fires),
// then Process of the delay, then the gate engine. Returns the gate bits.
struct Bench {
  GateEngine engine;
  SwingDelay swing;
  uint8_t Sample(bool step, int c, uint32_t index, int amount, float interval, uint32_t length) {
    if (step) swing.Schedule(&engine, c, index, amount, interval, length);
    swing.Process(&engine);
    return engine.Process();
  }
};

static void TestSchedule() {
  const float interval = 2000.0f;
  // Swing 0: every step starts on the sample it fires (same as no swing at all).
  {
    Bench b;
    for (uint32_t idx = 0; idx < 4; ++idx) {
      const uint8_t bits = b.Sample(true, 0, idx, 0, interval, 100);
      CHECK(bits & 1, "swing 0: gate starts at once (step %u)", idx);
      for (int i = 0; i < 1999; ++i) b.Sample(false, 0, 0, 0, interval, 100);
    }
  }
  // Swing 100: even steps at once, odd steps 1000 samples late, exactly.
  for (int amount = 1; amount <= 100; amount += 11) {
    const uint32_t delay = SwingDelay::DelaySamples(amount, interval);
    for (uint32_t idx = 0; idx < 4; ++idx) {
      Bench b;
      int first_high = -1;
      for (int i = 0; i < 2000 && first_high < 0; ++i) {
        const uint8_t bits = b.Sample(i == 0, 0, idx, amount, interval, 100);
        if (bits & 1) first_high = i;
      }
      const int expect = (idx & 1) ? static_cast<int>(delay) : 0;
      CHECK(first_high == expect, "swing %d step %u starts at %d, wanted %d", amount, idx, first_high, expect);
    }
  }
  // A gate that is still waiting when the next step fires is not lost.
  {
    Bench b;
    b.Sample(true, 0, 1, 100, interval, 50);  // waits 1000 samples
    CHECK(b.swing.waiting(0), "waiting");
    // The clock suddenly speeds up: the next step fires 10 samples later.
    for (int i = 0; i < 9; ++i) b.Sample(false, 0, 0, 100, interval, 50);
    b.Sample(true, 0, 2, 100, interval, 50);  // even step: starts at once
    CHECK(!b.swing.waiting(0), "the waiting gate was started");
  }
  // CutAll forgets waiting gates.
  {
    Bench b;
    b.Sample(true, 0, 1, 100, interval, 50);
    b.swing.CutAll();
    b.engine.CutAll();
    bool any = false;
    for (int i = 0; i < 3000; ++i) if (b.Sample(false, 0, 0, 100, interval, 50) & 1) any = true;
    CHECK(!any, "nothing fires after CutAll");
  }
  // Channels are independent.
  {
    Bench b;
    b.swing.Schedule(&b.engine, 0, 1, 100, interval, 50);
    b.swing.Schedule(&b.engine, 1, 1, 0, interval, 50);
    CHECK(b.swing.waiting(0) && !b.swing.waiting(1), "only the swung channel waits");
  }
}

// ------------------------------------------------- with the real clock system

// Runs one group's clock, a channel with every step a hit, and the swing, and
// records when each gate rises.
static void RunClock(int bpm, int swing, int ratio, std::vector<int>* step_at,
                     std::vector<int>* rise_at, std::vector<float>* interval_at) {
  ClockManager clock;
  EuclidChannel ch;
  Bench b;
  clock.Init();
  ch.Init();
  ch.SetSteps(16);
  ch.SetHits(16);
  clock.set_internal_bpm(StepsPerMinute(static_cast<float>(bpm)));
  clock.set_ratio(GROUP_T, ratio);
  bool was_high = false;
  for (int i = 0; i < 32000 * 12; ++i) {
    ClockInputs in = ClockInputs();
    ClockOutputs out;
    clock.Process(in, &out);
    bool step = false;
    uint32_t idx = 0;
    if (out.step[GROUP_T]) {
      if (ch.Tick(out.step_index[GROUP_T], 0)) {
        step = true;
        idx = out.step_index[GROUP_T];
        step_at->push_back(i);
        interval_at->push_back(out.interval[GROUP_T]);
      }
    }
    const uint32_t length = ComputeGateLength(
        static_cast<uint32_t>(out.interval[GROUP_T]), 50, 0, 0.0f, 1);
    const uint8_t bits = b.Sample(step, 0, idx, swing, out.interval[GROUP_T], length);
    const bool high = (bits & 1) != 0;
    if (high && !was_high) rise_at->push_back(i);
    was_high = high;
  }
}

static void TestWithClock() {
  const int bpms[] = {40, 120, 200};
  const int ratios[] = {kUnityRatio, kUnityRatio - 1, kUnityRatio + 1};
  const int amounts[] = {0, 25, 50, 100};
  for (size_t bi = 0; bi < 3; ++bi) {
    for (size_t ri = 0; ri < 3; ++ri) {
      for (size_t ai = 0; ai < 4; ++ai) {
        std::vector<int> steps, rises;
        std::vector<float> intervals;
        RunClock(bpms[bi], amounts[ai], ratios[ri], &steps, &rises, &intervals);
        CHECK(steps.size() > 8, "enough steps (%zu)", steps.size());
        // Every fired step gives exactly one gate, none lost, none added.
        // (A late gate may be cut by the next one when the clock is fast and
        // swing is full, but it still rises first, so the count holds. The last
        // step may not have started yet when the run ends.)
        CHECK(rises.size() + 1 >= steps.size() && rises.size() <= steps.size(),
              "bpm %d ratio %d swing %d: %zu steps, %zu gates", bpms[bi], ratios[ri],
              amounts[ai], steps.size(), rises.size());
        const size_t n = rises.size() < steps.size() ? rises.size() : steps.size();
        for (size_t k = 0; k < n; ++k) {
          // The step counter runs from 0, so the k-th step is index k.
          const bool odd = (k & 1) != 0;
          const uint32_t delay = odd ? SwingDelay::DelaySamples(amounts[ai], intervals[k]) : 0;
          // The engine may hold a gate back for the minimum low gap after a cut
          // one, so a gate is never earlier than planned and at most kMinGapSamples late.
          const int planned = steps[k] + static_cast<int>(delay);
          CHECK(rises[k] >= planned && rises[k] <= planned + static_cast<int>(kMinGapSamples),
                "bpm %d ratio %d swing %d step %zu: gate at %d, planned %d",
                bpms[bi], ratios[ri], amounts[ai], k, rises[k], planned);
          if (amounts[ai] == 0) {
            CHECK(rises[k] == steps[k], "swing 0 changes nothing (step %zu)", k);
          }
        }
      }
    }
  }
}

// ----------------------------------------------------- the swing page (TAP)

struct Rig {
  EuclidChannel channels[kNumChannels];
  ControlSurface cs;
  float raw[kNumChannels];
  bool buttons[kNumButtons];
  uint32_t now;
  Rig() : now(1000) {
    cs.Init(channels);
    for (int c = 0; c < kNumChannels; ++c) raw[c] = Raw(0.5f);
    for (int b = 0; b < kNumButtons; ++b) buttons[b] = false;
    Update();
  }
  void Update() { now += 1; cs.Update(raw, buttons, now); }
  void Turn(int c, float pos) {
    const float from = ControlSurface::KnobPosition(raw[c]);
    for (int i = 1; i <= 400; ++i) {
      raw[c] = Raw(from + (pos - from) * i / 400);
      Update();
    }
  }
  void Press(int b) { buttons[b] = true; Update(); }
  void Release(int b) { buttons[b] = false; Update(); }
};

static void TestPage() {
  Rig rig;
  for (int c = 0; c < kNumChannels; ++c) {
    CHECK(rig.cs.value(c, PAGE_SWING) == 0, "swing starts at 0");
    CHECK(rig.channels[c].swing_pct() == 0, "channel swing starts at 0");
  }
  // Holding TAP and turning channel 2's knob sets its swing only.
  rig.Press(BUTTON_EXT);
  CHECK(rig.cs.page() == PAGE_SWING, "TAP is the swing page");
  // The knob is at 0.5 and the stored value is 0, so it must be passed first.
  CHECK(rig.channels[2].swing_pct() == 0, "pressing TAP changes nothing");
  rig.Turn(2, 0.0f);
  rig.Turn(2, 1.0f);
  CHECK(rig.cs.value(2, PAGE_SWING) == 100, "knob at the top is swing 100");
  CHECK(rig.channels[2].swing_pct() == 100, "the channel got it");
  rig.Turn(2, 0.5f);
  CHECK(rig.cs.value(2, PAGE_SWING) == 50, "knob in the middle is swing 50, got %d", rig.cs.value(2, PAGE_SWING));
  for (int c = 0; c < kNumChannels; ++c) {
    if (c != 2) CHECK(rig.cs.value(c, PAGE_SWING) == 0, "channel %d untouched", c);
  }
  // Other pages are not disturbed.
  CHECK(rig.cs.value(2, PAGE_HITS) == 0, "hits untouched");
  rig.Release(BUTTON_EXT);
  CHECK(rig.cs.page() == PAGE_HITS, "back to hits");
  CHECK(rig.channels[2].swing_pct() == 50, "swing stays after release");
  // Pressing TAP again: the knob has not moved, so it is caught at once.
  rig.Press(BUTTON_EXT);
  CHECK(!rig.cs.locked(2), "the knob that set swing is still in step with it");
  CHECK(rig.cs.value(2, PAGE_SWING) == 50, "still 50");
  rig.Release(BUTTON_EXT);
  // A tap with no knob turned changes nothing.
  Rig r2;
  r2.Press(BUTTON_EXT);
  r2.Release(BUTTON_EXT);
  for (int c = 0; c < kNumChannels; ++c) CHECK(r2.cs.value(c, PAGE_SWING) == 0, "a plain tap changes no swing");
  // Holding TAP and then another modifier: the other page wins, as before.
  Rig r3;
  r3.Press(BUTTON_EXT);
  r3.Press(BUTTON_GATE);
  CHECK(r3.cs.page() == PAGE_GATE, "E pressed after TAP wins");
  r3.Release(BUTTON_GATE);
  CHECK(r3.cs.page() == PAGE_SWING, "back to swing while TAP is still held");
}

static void TestLed() {
  Rig rig;
  rig.Press(BUTTON_EXT);
  CHECK(rig.cs.led(BUTTON_EXT) == kLedGreen, "green while held, nothing waiting");
  // Turn a knob that is far from the stored value: the LED blinks.
  for (int i = 1; i <= 40; ++i) {
    rig.raw[1] = Raw(0.5f + 0.4f * i / 40);
    rig.Update();
  }
  bool saw_green = false, saw_off = false;
  for (int i = 0; i < 400; ++i) {
    rig.now += 7;
    rig.Update();
    const uint32_t l = rig.cs.led(BUTTON_EXT);
    if (l == kLedGreen) saw_green = true;
    if (l == kLedOff) saw_off = true;
    CHECK(l == kLedGreen || l == kLedOff, "the swing LED is green only");
  }
  CHECK(saw_green && saw_off, "it blinks while a knob is waiting to catch its value");
  CHECK(!ControlSurface::HasRedLed(BUTTON_EXT), "the EXT LED has no red");
}

// -------------------------------------------------------------------- saving

static void TestSaving() {
  // Every swing value with every hits and rotation value survives packing.
  for (int swing = 0; swing <= 100; ++swing) {
    for (int hits = 0; hits <= 16; ++hits) {
      for (int rot = 0; rot <= 15; ++rot) {
        SavedSettings s = DefaultSettings();
        s.value[3][SAVED_HITS] = static_cast<uint8_t>(hits);
        s.value[3][SAVED_ROTATION] = static_cast<uint8_t>(rot);
        SetSwing(&s, 3, swing);
        CHECK(GetSwing(s, 3) == swing, "swing %d back as %d", swing, GetSwing(s, 3));
        CHECK(HitsOf(s, 3) == hits, "hits %d back as %d", hits, HitsOf(s, 3));
        CHECK(RotationOf(s, 3) == rot, "rotation %d back as %d", rot, RotationOf(s, 3));
        CHECK(SettingsValid(s), "valid (swing %d hits %d rot %d)", swing, hits, rot);
        uint32_t words[kRecordWords];
        BuildRecord(s, words);
        SavedSettings back = DefaultSettings();
        CHECK(ParseRecord(words, &back) && SettingsEqual(s, back), "record round trip");
      }
    }
  }
  // Swing above 100 is not a swing: the record is refused.
  {
    SavedSettings s = DefaultSettings();
    s.value[0][SAVED_HITS] = 7 << 5;      // low 3 bits 7
    s.value[0][SAVED_ROTATION] = 15 << 4;  // high 4 bits 15 -> 127
    CHECK(GetSwing(s, 0) == 127, "127 decoded");
    CHECK(!SettingsValid(s), "swing 127 refused");
  }
  // Through the control surface: export, import, same values.
  TRng rng(11);
  for (int n = 0; n < 300; ++n) {
    Rig a;
    SavedSettings in = DefaultSettings();
    for (int c = 0; c < kNumChannels; ++c) {
      in.value[c][SAVED_STEPS] = static_cast<uint8_t>(rng.Range(1, 16));
      in.value[c][SAVED_HITS] = static_cast<uint8_t>(rng.Range(0, in.value[c][SAVED_STEPS]));
      in.value[c][SAVED_ROTATION] = static_cast<uint8_t>(rng.Range(0, in.value[c][SAVED_STEPS] - 1));
      SetSwing(&in, c, rng.Range(0, 100));
    }
    a.cs.Import(in);
    for (int c = 0; c < kNumChannels; ++c) {
      CHECK(a.cs.value(c, PAGE_SWING) == GetSwing(in, c), "imported swing");
      a.channels[c].Refresh();
      CHECK(a.channels[c].swing_pct() == GetSwing(in, c), "channel has the imported swing");
      CHECK(a.channels[c].steps() == in.value[c][SAVED_STEPS], "steps intact");
      CHECK(a.cs.value(c, PAGE_ROTATION) == in.value[c][SAVED_ROTATION] % 16, "rotation intact");
    }
    SavedSettings out = DefaultSettings();
    a.cs.Export(&out);
    CHECK(SettingsValid(out), "export is valid");
    CHECK(SettingsEqual(in, out), "export equals what was imported");
  }
  // Settings saved before swing existed (no flag, any old bytes) load with no
  // swing and keep every other value as it was.
  for (int n = 0; n < 200; ++n) {
    SavedSettings old = DefaultSettings();
    old.x_mode = 0;
    for (int c = 0; c < kNumChannels; ++c) {
      old.value[c][SAVED_STEPS] = static_cast<uint8_t>(rng.Range(1, 16));
      old.value[c][SAVED_HITS] = static_cast<uint8_t>(rng.Range(0, 32));
      old.value[c][SAVED_ROTATION] = static_cast<uint8_t>(rng.Range(0, 31));
      old.value[c][SAVED_GATE] = static_cast<uint8_t>(rng.Range(1, 99));
    }
    CHECK(SettingsValid(old), "old record valid");
    uint32_t words[kRecordWords];
    BuildRecord(old, words);
    SavedSettings parsed = DefaultSettings();
    CHECK(ParseRecord(words, &parsed), "old record parses");
    Rig a;
    a.cs.Import(parsed);
    for (int c = 0; c < kNumChannels; ++c) {
      CHECK(a.cs.value(c, PAGE_SWING) == 0, "old record: no swing");
      CHECK(a.cs.value(c, PAGE_GATE) == old.value[c][SAVED_GATE], "old record: gate kept");
      CHECK(a.cs.value(c, PAGE_STEPS) == old.value[c][SAVED_STEPS], "old record: steps kept");
    }
  }
  // Reset to stock clears swing.
  {
    Rig a;
    SavedSettings in = DefaultSettings();
    for (int c = 0; c < kNumChannels; ++c) SetSwing(&in, c, 60);
    a.cs.Import(in);
    float knobs[kNumChannels] = {0, 0, 0, 0, 0, 0};
    a.cs.ResetToStock(knobs);
    for (int c = 0; c < kNumChannels; ++c) {
      CHECK(a.cs.value(c, PAGE_SWING) == 0, "reset clears swing");
      CHECK(a.channels[c].swing_pct() == 0, "reset clears the channel's swing");
    }
  }
}

// ------------------------------------------------------- tap tempo coexists

static void TestTapTempo() {
  // A quick tap with no knob turned is a tap and gives a tempo; a press with a
  // knob turned is swing and is not a tap.
  {
    Rig rig;
    TapTempo tap;
    tap.Init();
    float knobs[kNumChannels];
    int taps = 0, tempos = 0;
    uint32_t t = 5000;
    for (int k = 0; k < 4; ++k) {
      for (int c = 0; c < kNumChannels; ++c) knobs[c] = rig.raw[c];
      rig.buttons[BUTTON_EXT] = true;
      tap.Update(t, true, knobs, true);
      rig.Update();
      t += 80;
      rig.buttons[BUTTON_EXT] = false;
      tap.Update(t, false, knobs, true);
      rig.Update();
      if (tap.tap()) ++taps;
      if (tap.tempo_updated()) ++tempos;
      t += 420;
    }
    CHECK(taps == 4 && tempos == 3, "plain taps still give tempo: %d taps %d tempos", taps, tempos);
    CHECK(tap.bpm() > 119.0f && tap.bpm() < 121.0f, "500 ms taps are 120 BPM, got %f", tap.bpm());
    for (int c = 0; c < kNumChannels; ++c) CHECK(rig.cs.value(c, PAGE_SWING) == 0, "taps leave swing alone");
  }
  {
    Rig rig;
    TapTempo tap;
    tap.Init();
    float knobs[kNumChannels];
    uint32_t t = 5000;
    bool any_tap = false;
    for (int c = 0; c < kNumChannels; ++c) knobs[c] = rig.raw[c];
    rig.buttons[BUTTON_EXT] = true;
    tap.Update(t, true, knobs, true);
    rig.Update();
    // Turn channel 0's knob while holding.
    for (int i = 1; i <= 100; ++i) {
      rig.raw[0] = Raw(0.5f - 0.5f * i / 100);
      for (int c = 0; c < kNumChannels; ++c) knobs[c] = rig.raw[c];
      t += 2;
      tap.Update(t, true, knobs, true);
      rig.Update();
    }
    for (int i = 1; i <= 100; ++i) {
      rig.raw[0] = Raw(0.8f * i / 100);
      for (int c = 0; c < kNumChannels; ++c) knobs[c] = rig.raw[c];
      t += 2;
      tap.Update(t, true, knobs, true);
      rig.Update();
    }
    rig.buttons[BUTTON_EXT] = false;
    tap.Update(t + 10, false, knobs, true);
    if (tap.tap()) any_tap = true;
    rig.Update();
    CHECK(!any_tap, "holding TAP and turning a knob is not a tap");
    CHECK(rig.cs.value(0, PAGE_SWING) == 80, "and it set the swing, got %d", rig.cs.value(0, PAGE_SWING));
  }
}

int main() {
  TestDelaySamples();
  TestSchedule();
  TestWithClock();
  TestPage();
  TestLed();
  TestSaving();
  TestTapTempo();
  printf("%d checks, %d failures\n", g_checks, g_failures);
  if (g_failures == 0) printf("ALL SWING TESTS PASSED\n");
  return g_failures == 0 ? 0 : 1;
}
