// PC tests for ratchets: more hits than steps. A step then plays several times
// ("sub-hits"). Covers how the channel counts them, and how the step scheduler
// places them in time with swing, gate length, probability and the speed limit.

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <vector>

#include "marbles/euclid/clock_manager.h"
#include "marbles/euclid/euclid_channel.h"
#include "marbles/euclid/euclid_pattern.h"
#include "marbles/euclid/gate_engine.h"
#include "marbles/euclid/gate_length.h"
#include "marbles/euclid/pass_through.h"
#include "marbles/euclid/ratchet.h"
#include "marbles/euclid/rng.h"
#include "marbles/euclid/swing.h"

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

// ------------------------------------------------------------- the channel

// Every pattern length, every hit count 0..16, every rotation: the counts add
// up to the hits, are as even as they can be, and follow the old pattern when
// there are no more hits than steps.
static void TestCounts() {
  for (int steps = 1; steps <= 16; ++steps) {
    for (int hits = 0; hits <= 16; ++hits) {
      for (int rot = 0; rot < steps; ++rot) {
        EuclidChannel c;
        c.SetSteps(steps);
        c.SetHits(hits);
        c.SetRotation(rot);
        int total = 0;
        int lo = 99, hi = -1;
        for (int p = 0; p < steps; ++p) {
          const int n = c.SubhitCount(p);
          total += n;
          if (n < lo) lo = n;
          if (n > hi) hi = n;
          CHECK(n >= 0 && n <= 16, "steps %d hits %d: count %d out of range", steps, hits, n);
          // Free-running step counter: the same step a bar later.
          CHECK(c.SubhitCount(p + 3 * steps) == n, "count differs a bar later");
        }
        CHECK(c.hits() == hits && c.steps() == steps, "settings not kept: %d in %d", hits, steps);
        CHECK(total == hits, "steps %d hits %d rot %d: counts add up to %d", steps, hits, rot, total);
        CHECK(hi - lo <= 1 || hits < steps, "steps %d hits %d: uneven counts %d..%d", steps, hits, lo, hi);
        if (hits <= steps) {
          CHECK(hi <= 1, "no more hits than steps: no ratchets");
          for (int p = 0; p < steps; ++p) {
            CHECK((c.SubhitCount(p) == 1) == PatternHit(BuildPattern(hits, steps, rot), p),
                  "steps %d hits %d rot %d: old pattern differs at %d", steps, hits, rot, p);
          }
        } else {
          CHECK(lo >= hits / steps && hi <= hits / steps + 1, "steps %d hits %d: counts %d..%d", steps, hits, lo, hi);
          CHECK(lo >= 1, "every step plays when hits exceed steps");
          // The steps that play once more are spread like a Euclidean pattern.
          const uint32_t extra = BuildPattern(hits % steps, steps, rot);
          for (int p = 0; p < steps; ++p) {
            CHECK(c.SubhitCount(p) == hits / steps + (PatternHit(extra, p) ? 1 : 0),
                  "steps %d hits %d rot %d: extras not Euclidean at %d", steps, hits, rot, p);
          }
          CHECK(c.mask() == BuildPattern(steps, steps, 0), "every step plays");
        }
      }
    }
  }
}

// Rotation moves a ratchet pattern later in time, like any other.
static void TestRotationOfRatchets() {
  for (int steps = 2; steps <= 16; ++steps) {
    for (int hits = steps + 1; hits <= 16; ++hits) {
      for (int rot = 1; rot < steps; ++rot) {
        EuclidChannel a, b;
        a.SetSteps(steps); a.SetHits(hits); a.SetRotation(0);
        b.SetSteps(steps); b.SetHits(hits); b.SetRotation(rot);
        for (int p = 0; p < steps; ++p) {
          CHECK(b.SubhitCount(p) == a.SubhitCount((p + steps - rot) % steps),
                "steps %d hits %d rot %d: step %d not rotated", steps, hits, rot, p);
        }
      }
    }
  }
}

// Changing hits or steps only takes effect at the next tick, like before.
static void TestStaged() {
  EuclidChannel c;
  c.SetSteps(8);
  c.SetHits(4);
  CHECK(c.SubhitCount(0) + c.SubhitCount(1) + c.SubhitCount(2) + c.SubhitCount(3) +
            c.SubhitCount(4) + c.SubhitCount(5) + c.SubhitCount(6) + c.SubhitCount(7) == 4,
        "4 hits in 8");
  c.SetHits(12);
  // SubhitCount applies staged settings first, so it already sees 12.
  int total = 0;
  for (int p = 0; p < 8; ++p) total += c.SubhitCount(p);
  CHECK(total == 12, "12 hits in 8 steps: %d", total);
  c.SetSteps(3);          // 12 hits in 3 steps: 4 each
  for (int p = 0; p < 3; ++p) CHECK(c.SubhitCount(p) == 4, "4 per step");
  c.SetSteps(16);         // back to a plain pattern, hits kept at 12
  total = 0;
  for (int p = 0; p < 16; ++p) total += c.SubhitCount(p);
  CHECK(total == 12 && c.hits() == 12, "hits survive going back to 16 steps");
}

static void TestRollAndTick() {
  EuclidChannel c;
  c.SetSteps(4);
  c.SetHits(4);
  c.set_probability_pct(100);
  CHECK(c.Roll(0) && c.Roll(0xffffffffu), "100 percent always plays");
  c.set_probability_pct(0);
  CHECK(!c.Roll(0) && !c.Roll(0xffffffffu), "0 percent never plays");
  c.set_probability_pct(30);
  TRng rng(5);
  int played = 0;
  const int n = 100000;
  for (int i = 0; i < n; ++i) played += c.Roll(rng.Next()) ? 1 : 0;
  CHECK(played > n * 0.29 && played < n * 0.31, "30 percent played %d of %d", played, n);
  // Tick() is still SubhitCount() > 0 and Roll() for plain patterns.
  for (int steps = 1; steps <= 16; ++steps) {
    for (int hits = 0; hits <= steps; ++hits) {
      EuclidChannel a;
      a.SetSteps(steps); a.SetHits(hits);
      a.set_probability_pct(50);
      TRng r1(steps * 100 + hits), r2(steps * 100 + hits);
      for (int s = 0; s < 3 * steps; ++s) {
        const uint32_t rnd = r1.Next();
        r2.Next();
        const bool tick = a.Tick(s, rnd);
        const bool parts = a.SubhitCount(s) > 0 && a.Roll(rnd);
        CHECK(tick == parts, "Tick differs from SubhitCount+Roll");
      }
    }
  }
  // A pass-through channel with more hits than steps passes everything.
  EuclidChannel p;
  p.SetSteps(4);
  p.SetHits(9);
  CHECK(PassChance(&p) == kPassAlways, "ratchet hits pass every pulse, got %u", static_cast<unsigned>(PassChance(&p)));
  p.SetHits(2);
  CHECK(PassChance(&p) == kPassAlways / 2, "2 of 4 passes half");
}

// --------------------------------------------------------------- scheduling

// Runs a scheduler and engine for `samples`, recording the output of channel 0.
struct Trace {
  std::vector<uint8_t> high;
  std::vector<int> rise;   // sample of each rising edge
  std::vector<int> fall;   // sample of each falling edge (first low sample)
  void Finish() {
    rise.clear();
    fall.clear();
    for (size_t i = 0; i < high.size(); ++i) {
      const bool prev = i > 0 && high[i - 1];
      if (high[i] && !prev) rise.push_back(static_cast<int>(i));
      if (!high[i] && prev) fall.push_back(static_cast<int>(i));
    }
  }
};

// One step at sample 0, then `after` more samples.
static Trace RunStep(int step_index, int swing, float interval, int count,
                     uint32_t bits, int gate, int random, int window,
                     int samples, uint32_t seed = 1) {
  GateEngine engine;
  StepScheduler sched;
  Rng rng;
  rng.Seed(seed * 2654435761u + 12345u);  // small seeds start with tiny numbers
  Trace t;
  sched.Schedule(&engine, 0, step_index, swing, interval, count, bits, gate, random, window, &rng);
  for (int i = 0; i < samples; ++i) {
    sched.Process(&engine);
    t.high.push_back(engine.Process() & 1);
  }
  t.Finish();
  return t;
}

// A step that plays once behaves exactly as SwingDelay did: same gates on
// the same samples, including when steps pile up (a clock that speeds up).
static void TestSingleStepMatchesSwingDelay() {
  TRng rng(2024);
  for (int trial = 0; trial < 400; ++trial) {
    GateEngine ea, eb;
    SwingDelay old_sched;
    StepScheduler new_sched;
    Rng ra, rb;
    ra.Seed(trial + 1);
    rb.Seed(trial + 1);
    const int swing = rng.Range(0, 100);
    const int gate = rng.Range(1, 99);
    const int random = rng.Range(0, 100);
    uint32_t step = rng.Range(0, 5);
    int next_step_at = 0;
    float interval = 500.0f + static_cast<float>(rng.Range(0, 20000));
    for (int i = 0; i < 60000; ++i) {
      if (i == next_step_at) {
        const int window = rng.Range(1, 4);
        // The old way: length first, then the delay.
        const uint32_t length = ComputeGateLength(
            static_cast<uint32_t>(interval), gate, random, ra.Float01(), window);
        old_sched.Schedule(&ea, 0, step, swing, interval, length);
        new_sched.Schedule(&eb, 0, step, swing, interval, 1, 1u, gate, random, window, &rb);
        ++step;
        // Mostly regular steps, sometimes one too early or a new tempo.
        int gap = static_cast<int>(interval);
        if (rng.Range(0, 5) == 0) gap = rng.Range(150, gap + 1);
        if (rng.Range(0, 9) == 0) interval = 500.0f + static_cast<float>(rng.Range(0, 20000));
        next_step_at = i + (gap < 1 ? 1 : gap);
      }
      old_sched.Process(&ea);
      new_sched.Process(&eb);
      const uint8_t oa = ea.Process();
      const uint8_t ob = eb.Process();
      CHECK(oa == ob, "trial %d sample %d: old %d new %d", trial, i, oa, ob);
      if (oa != ob) break;
    }
  }
}

// 4 sub-hits in a 4000 sample step: evenly spaced, each gate a share of the
// sub-step, and nothing left over for the rest of the step.
static void TestEvenSpacing() {
  Trace t = RunStep(0, 0, 4000.0f, 4, 0xf, 50, 0, 1, 4000);
  CHECK(t.rise.size() == 4, "4 sub-hits, got %d", static_cast<int>(t.rise.size()));
  for (size_t i = 0; i < t.rise.size() && i < 4; ++i) {
    CHECK(t.rise[i] == static_cast<int>(1000 * i), "sub-hit %d at %d", static_cast<int>(i), t.rise[i]);
    CHECK(t.fall[i] - t.rise[i] == 500, "gate %d lasts %d, wanted 500", static_cast<int>(i), t.fall[i] - t.rise[i]);
  }
  // 25 percent gate: a quarter of the sub-step.
  t = RunStep(0, 0, 4000.0f, 4, 0xf, 25, 0, 1, 4000);
  CHECK(t.fall.size() == 4 && t.fall[0] - t.rise[0] == 250, "25 percent of a sub-step");
  // Three sub-hits in 3000 samples.
  t = RunStep(0, 0, 3000.0f, 3, 0x7, 50, 0, 1, 3000);
  CHECK(t.rise.size() == 3 && t.rise[0] == 0 && t.rise[1] == 1000 && t.rise[2] == 2000,
        "three sub-hits at 0, 1000, 2000");
  // 16 sub-hits (16 hits on 1 step) in 32000 samples (a 1 s step): every 2000.
  t = RunStep(0, 0, 32000.0f, 16, 0xffff, 50, 0, 1, 32000);
  CHECK(t.rise.size() == 16, "16 sub-hits, got %d", static_cast<int>(t.rise.size()));
  for (size_t i = 0; i < t.rise.size() && i < 16; ++i)
    CHECK(t.rise[i] == static_cast<int>(2000 * i), "sub-hit %d at %d", static_cast<int>(i), t.rise[i]);
  // Straight steps have no delay on even or odd steps without swing.
  t = RunStep(1, 0, 4000.0f, 2, 0x3, 50, 0, 1, 4000);
  CHECK(t.rise.size() == 2 && t.rise[0] == 0 && t.rise[1] == 2000, "odd step, no swing: no delay");
}

// Swing delays a whole odd step; the sub-hits then share what is left of the
// step, so they all still start before the next step.
static void TestSwingedRatchet() {
  // Even steps are never delayed.
  Trace t = RunStep(2, 100, 4000.0f, 2, 0x3, 50, 0, 1, 4000);
  CHECK(t.rise.size() == 2 && t.rise[0] == 0 && t.rise[1] == 2000, "even step ignores swing");
  // Odd step, full swing: delayed by half a step (2000); two sub-hits share
  // the remaining 2000: at 2000 and 3000.
  t = RunStep(3, 100, 4000.0f, 2, 0x3, 50, 0, 1, 4000);
  CHECK(t.rise.size() == 2 && t.rise[0] == 2000 && t.rise[1] == 3000,
        "full swing: %d, %d", t.rise.size() > 0 ? t.rise[0] : -1, t.rise.size() > 1 ? t.rise[1] : -1);
  CHECK(t.fall.size() >= 1 && t.fall[0] - t.rise[0] == 500, "gate is half of the 1000 sub-step");
  // Half swing: delay 1000; four sub-hits in the remaining 3000: every 750.
  t = RunStep(1, 50, 4000.0f, 4, 0xf, 50, 0, 1, 4000);
  CHECK(t.rise.size() == 4 && t.rise[0] == 1000 && t.rise[1] == 1750 && t.rise[2] == 2500 && t.rise[3] == 3250,
        "half swing, four sub-hits");
  // A single hit on an odd step: as before, delay only.
  t = RunStep(1, 100, 4000.0f, 1, 0x1, 50, 0, 1, 8000);
  CHECK(t.rise.size() == 1 && t.fall.size() == 1 && t.rise[0] == 2000 && t.fall[0] - t.rise[0] == 2000,
        "single hit on an odd step keeps its old length");
}

// Probability: only the sub-hits whose bit is set play; the others are
// silent but keep their place.
static void TestPlayBits() {
  Trace t = RunStep(0, 0, 3000.0f, 3, 0x5, 50, 0, 1, 3000);
  CHECK(t.rise.size() == 2 && t.rise[0] == 0 && t.rise[1] == 2000, "sub-hits 0 and 2 only");
  t = RunStep(0, 0, 3000.0f, 3, 0x2, 50, 0, 1, 3000);
  CHECK(t.rise.size() == 1 && t.rise[0] == 1000, "sub-hit 1 only, at its own place");
  t = RunStep(0, 0, 3000.0f, 3, 0x0, 50, 0, 1, 3000);
  CHECK(t.rise.empty(), "nothing plays");
}

// The random gate length works inside the sub-step.
static void TestRandomGate() {
  for (uint32_t seed = 1; seed < 200; ++seed) {
    Trace t = RunStep(0, 0, 8000.0f, 4, 0xf, 10, 100, 1, 8000, seed);
    CHECK(t.rise.size() == 4, "four sub-hits");
    for (size_t i = 0; i < t.fall.size() && i < t.rise.size(); ++i) {
      const int len = t.fall[i] - t.rise[i];
      CHECK(len >= 200 && len <= 2000 - static_cast<int>(kMinGapSamples), "random gate %d outside 200..%d", len, 2000 - static_cast<int>(kMinGapSamples));
    }
  }
  // The "next hit is several steps away" window only applies to a step that
  // plays once; sub-hits stay inside their own sub-step whatever it is.
  for (uint32_t seed = 1; seed < 200; ++seed) {
    Trace t = RunStep(0, 0, 8000.0f, 4, 0xf, 10, 100, 4, 8000, seed);
    CHECK(t.rise.size() == 4 && t.fall.size() == 4, "four sub-hits");
    for (size_t i = 0; i < t.fall.size() && i < t.rise.size(); ++i) {
      CHECK(t.fall[i] - t.rise[i] <= 2000 - static_cast<int>(kMinGapSamples), "ratchet gate %d ignores the sub-step", t.fall[i] - t.rise[i]);
    }
  }
  // A step that plays once still reaches towards the next hit.
  bool reached = false;
  for (uint32_t seed = 1; seed < 200; ++seed) {
    Trace t = RunStep(0, 0, 8000.0f, 1, 0x1, 10, 100, 4, 40000, seed);
    if (!t.fall.empty() && t.fall[0] - t.rise[0] > 8000) reached = true;
  }
  CHECK(reached, "a single hit can still reach past one step");
}

// A fast tempo has no room for all of the sub-hits: a sub-step is never
// shorter than 4 ms (128 samples).
static void TestSpeedLimit() {
  CHECK(StepScheduler::FittingSubhits(16, 32000.0f, 0) == 16, "slow: all fit");
  CHECK(StepScheduler::FittingSubhits(16, 1600.0f, 0) == 12, "300 BPM, 16 hits: 12 fit, got %d", StepScheduler::FittingSubhits(16, 1600.0f, 0));
  CHECK(StepScheduler::FittingSubhits(4, 100.0f, 0) == 1, "never fewer than one");
  CHECK(StepScheduler::FittingSubhits(16, 1600.0f, 800) == 6, "swing takes room: got %d", StepScheduler::FittingSubhits(16, 1600.0f, 800));
  CHECK(StepScheduler::FittingSubhits(0, 1600.0f, 0) == 1, "count below 1 counts as 1");
  CHECK(StepScheduler::FittingSubhits(40, 99999.0f, 0) == 16, "never more than 16");
  Trace t = RunStep(0, 0, 600.0f, 16, 0xffff, 50, 0, 1, 600);
  CHECK(t.rise.size() == 4, "600 samples hold 4 sub-hits, got %d", static_cast<int>(t.rise.size()));
  for (size_t i = 1; i < t.rise.size(); ++i)
    CHECK(t.rise[i] - t.rise[i - 1] >= 128, "sub-hits closer than 4 ms");
  t = RunStep(0, 0, 100.0f, 16, 0xffff, 50, 0, 1, 100);
  CHECK(t.rise.size() == 1, "a very fast step plays once, got %d", static_cast<int>(t.rise.size()));
}

// A new step arriving while sub-hits of the last are still waiting starts the
// next waiting one and drops the rest, never losing the step altogether.
static void TestFlush() {
  GateEngine engine;
  StepScheduler sched;
  Rng rng;
  sched.Schedule(&engine, 0, 0, 0, 4000.0f, 4, 0xf, 50, 0, 1, &rng);  // fires #0 now
  for (int i = 0; i < 10; ++i) {
    sched.Process(&engine);
    engine.Process();
  }
  CHECK(sched.waiting(0), "sub-hits still waiting");
  sched.Schedule(&engine, 0, 1, 0, 4000.0f, 1, 0x1, 50, 0, 1, &rng);
  // The leftovers of the old step are gone; only the new step's gate remains.
  int rises = 0;
  bool prev = false;
  for (int i = 0; i < 4000; ++i) {
    sched.Process(&engine);
    const bool h = (engine.Process() & 1) != 0;
    if (h && !prev) ++rises;
    prev = h;
  }
  CHECK(rises <= 2, "old step's leftovers were dropped, %d rises", rises);
  CHECK(!sched.waiting(0), "nothing waits after the new step");
  // CutAll forgets waiting sub-hits.
  sched.Schedule(&engine, 0, 2, 0, 4000.0f, 4, 0xf, 50, 0, 1, &rng);
  sched.CutAll();
  engine.CutAll();
  CHECK(!sched.waiting(0), "CutAll cleared the waiting sub-hits");
  rises = 0;
  for (int i = 0; i < 4000; ++i) {
    sched.Process(&engine);
    rises += (engine.Process() & 1) ? 1 : 0;
  }
  CHECK(rises == 0, "nothing plays after CutAll");
}

// Many random settings, steps back to back at a steady rate: every gate starts
// where it should, lasts what it should, and there is always a real gap.
static void TestFuzzTiming() {
  TRng rng(77);
  for (int trial = 0; trial < 3000; ++trial) {
    const int interval = rng.Range(1000, 24000);
    const int count = rng.Range(1, 16);
    const int swing = rng.Range(0, 100);
    const int gate = rng.Range(1, 40);   // short enough that gates end before the next step
    const int steps = 6;
    GateEngine engine;
    StepScheduler sched;
    Rng r;
    r.Seed(trial + 1);
    Trace t;
    std::vector<uint32_t> bits(steps);
    for (int s = 0; s < steps; ++s) bits[s] = rng.Next() & ((1u << count) - 1);
    for (int i = 0; i < interval * (steps + 1); ++i) {
      if (i % interval == 0 && i / interval < steps) {
        sched.Schedule(&engine, 0, i / interval, swing, static_cast<float>(interval),
                       count, bits[i / interval], gate, 0, 1, &r);
      }
      sched.Process(&engine);
      t.high.push_back(engine.Process() & 1);
    }
    t.Finish();
    // Expected sub-hit starts, worked out independently of the scheduler.
    std::vector<double> want_start, want_len;
    for (int s = 0; s < steps; ++s) {
      const double delay = (s & 1) ? floor(interval * 0.5 * swing * 0.01) : 0.0;
      const int n = StepScheduler::FittingSubhits(count, static_cast<float>(interval), static_cast<uint32_t>(delay));
      const double span = n == 1 ? interval : (interval - delay) / n;
      for (int j = 0; j < n; ++j) {
        if (((bits[s] >> j) & 1) == 0) continue;
        want_start.push_back(s * static_cast<double>(interval) + delay + span * j);
        double len = floor(span) * gate * 0.01 + 0.5;
        if (len < 64) len = 64;
        if (len > floor(span) - 64) len = floor(span) - 64;
        if (floor(span) < 128) len = floor(span) / 2 < 1 ? 1 : floor(span / 2);
        want_len.push_back(len);
      }
    }
    CHECK(t.rise.size() == want_start.size(), "trial %d: %d gates, wanted %d (interval %d count %d swing %d)",
          trial, static_cast<int>(t.rise.size()), static_cast<int>(want_start.size()), interval, count, swing);
    if (t.rise.size() != want_start.size()) continue;
    for (size_t i = 0; i < t.rise.size(); ++i) {
      CHECK(fabs(t.rise[i] - want_start[i]) <= 2.0, "trial %d gate %d starts %d, wanted %.1f", trial, static_cast<int>(i), t.rise[i], want_start[i]);
      CHECK(fabs((t.fall[i] - t.rise[i]) - want_len[i]) <= 2.0, "trial %d gate %d lasts %d, wanted %.1f", trial, static_cast<int>(i), t.fall[i] - t.rise[i], want_len[i]);
      if (i > 0) CHECK(t.rise[i] - t.fall[i - 1] >= static_cast<int>(kMinGapSamples), "trial %d: gap %d", trial, t.rise[i] - t.fall[i - 1]);
    }
  }
}

// Wild settings and a clock that keeps changing speed: the output always has
// a real gap between gates, and a gate is never shorter than 1 sample.
static void TestFuzzWild() {
  TRng rng(4242);
  for (int trial = 0; trial < 600; ++trial) {
    GateEngine engine;
    StepScheduler sched;
    Rng r;
    r.Seed(trial + 9);
    int low_run = 1 << 20;
    int next_at = 0;
    uint32_t step = 0;
    bool prev = false;
    for (int i = 0; i < 80000; ++i) {
      if (i == next_at) {
        const int interval = rng.Range(60, 20000);
        const int count = rng.Range(1, 16);
        sched.Schedule(&engine, 0, step++, rng.Range(0, 100), static_cast<float>(interval),
                       count, rng.Next() & ((1u << count) - 1), rng.Range(1, 99),
                       rng.Range(0, 100), rng.Range(1, 8), &r);
        next_at = i + (rng.Range(0, 4) == 0 ? rng.Range(1, interval) : interval);
      }
      sched.Process(&engine);
      const bool h = (engine.Process() & 1) != 0;
      if (h && !prev) {
        // The engine promises a real low gap before every new gate, except
        // right at power-up.
        CHECK(low_run >= static_cast<int>(kMinGapSamples), "trial %d sample %d: gap of only %d", trial, i, low_run);
      }
      low_run = h ? 0 : low_run + 1;
      prev = h;
    }
  }
}

// --------------------------------------------------------------- end to end

// The firmware's per-step function with a clock: hits over steps give the
// right number of gates per bar, and nothing leaks into other channels.
static void TestEndToEnd() {
  const int cases[][2] = {{8, 12}, {4, 16}, {16, 16}, {5, 7}, {3, 16}, {1, 9}, {16, 5}, {7, 7}, {7, 3}};
  for (size_t k = 0; k < sizeof(cases) / sizeof(cases[0]); ++k) {
    const int steps = cases[k][0];
    const int hits = cases[k][1];
    ClockManager clock;
    GateEngine engine;
    StepScheduler sched;
    EuclidChannel channels[kNumChannels];
    Rng rng;
    clock.set_internal_bpm(120.0f);   // a step is 16000 samples
    channels[2].SetSteps(steps);
    channels[2].SetHits(hits);
    int rises[kNumChannels] = {0};
    bool prev[kNumChannels] = {false};
    const int bars = 10;
    const uint32_t samples = static_cast<uint32_t>(bars) * steps * 16000u + 20000u;
    for (uint32_t i = 0; i < samples; ++i) {
      ClockInputs in = ClockInputs();
      ClockOutputs out;
      clock.Process(in, &out);
      for (int g = 0; g < kNumGroups; ++g) {
        if (!out.step[g]) continue;
        for (int c = g * 3; c < g * 3 + 3; ++c) {
          TickChannel(&channels[c], &sched, &engine, &rng, c, out.step_index[g], out.interval[g]);
        }
      }
      sched.Process(&engine);
      const uint8_t bits = engine.Process();
      for (int c = 0; c < kNumChannels; ++c) {
        const bool h = (bits >> c) & 1;
        if (h && !prev[c]) ++rises[c];
        prev[c] = h;
      }
    }
    // A channel with 16 steps at the default pattern plays 4 hits per bar;
    // channel 2 is ours. Allow one bar of slack for where the clock starts.
    CHECK(rises[2] >= hits * (bars - 1) && rises[2] <= hits * (bars + 2),
          "%d hits in %d steps: %d gates in %d bars", hits, steps, rises[2], bars);
    for (int c = 0; c < kNumChannels; ++c) {
      if (c == 2) continue;
      // The other channels are at the stock 4 in 16.
      CHECK(rises[c] > 0, "channel %d should still play", c);
    }
  }
}

// Probability applies to each sub-hit separately.
static void TestProbabilityPerSubhit() {
  GateEngine engine;
  StepScheduler sched;
  EuclidChannel ch;
  Rng rng;
  ch.SetSteps(1);
  ch.SetHits(8);            // 8 sub-hits in every step
  ch.set_probability_pct(50);
  int rises = 0;
  bool prev = false;
  const int steps = 400;
  const int interval = 8000;
  for (int i = 0; i < steps * interval; ++i) {
    if (i % interval == 0) TickChannel(&ch, &sched, &engine, &rng, 0, static_cast<uint32_t>(i / interval), static_cast<float>(interval));
    sched.Process(&engine);
    const bool h = (engine.Process() & 1) != 0;
    if (h && !prev) ++rises;
    prev = h;
  }
  const int total = steps * 8;
  CHECK(rises > total * 0.45 && rises < total * 0.55, "50 percent of %d sub-hits played %d", total, rises);
}

int main() {
  TestCounts();
  TestRotationOfRatchets();
  TestStaged();
  TestRollAndTick();
  TestSingleStepMatchesSwingDelay();
  TestEvenSpacing();
  TestSwingedRatchet();
  TestPlayBits();
  TestRandomGate();
  TestSpeedLimit();
  TestFlush();
  TestFuzzTiming();
  TestFuzzWild();
  TestEndToEnd();
  TestProbabilityPerSubhit();
  printf("%d checks, %d failures\n", g_checks, g_failures);
  if (g_failures == 0) printf("ALL RATCHET TESTS PASSED\n");
  return g_failures == 0 ? 0 : 1;
}
