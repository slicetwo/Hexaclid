// PC tests for the orange mode routing: CLK:A passes to channels ONE to SIX,
// CLK:B to FOUR to SIX, and each passing channel keeps the incoming timing
// and gate length.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <vector>

#include "marbles/euclid/gate_length.h"
#include "marbles/euclid/pass_through.h"
#include "marbles/euclid/rng.h"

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

// The routing table: every combination of mode and patched jacks.
static void TestRouting() {
  for (int mode = 0; mode < 2; ++mode) {
    for (int a = 0; a < 2; ++a) {
      for (int b = 0; b < 2; ++b) {
        const PassRoute r = RoutePass(mode != 0, a != 0, b != 0);
        const bool want_t = mode && a;
        const bool want_x = mode && (a || b);
        CHECK(r.t_on == want_t, "mode %d A %d B %d: ONE-THREE %d", mode, a, b, r.t_on);
        CHECK(r.x_on == want_x, "mode %d A %d B %d: FOUR-SIX %d", mode, a, b, r.x_on);
        if (want_x) CHECK(r.x_from_a == !b, "mode %d A %d B %d: FOUR-SIX source", mode, a, b);
      }
    }
  }
  // The four cases that matter, spelled out.
  PassRoute r = RoutePass(true, true, false);
  CHECK(r.t_on && r.x_on && r.x_from_a, "A only: all six pass CLK:A");
  r = RoutePass(true, true, true);
  CHECK(r.t_on && r.x_on && !r.x_from_a, "A and B: ONE-THREE pass A, FOUR-SIX pass B");
  r = RoutePass(true, false, true);
  CHECK(!r.t_on && r.x_on && !r.x_from_a, "B only: FOUR-SIX pass B, ONE-THREE play patterns");
  r = RoutePass(true, false, false);
  CHECK(!r.t_on && !r.x_on, "nothing patched: nothing passes");
  r = RoutePass(false, true, true);
  CHECK(!r.t_on && !r.x_on, "not in orange mode: nothing passes");
  CHECK(RoutePass(true, true, false) == RoutePass(true, true, false), "equal routes compare equal");
  CHECK(RoutePass(true, true, false) != RoutePass(true, true, true), "different routes differ");
}

// A clock made of irregular pulses with different gate lengths.
struct Pulse { int start; int length; };

static std::vector<Pulse> MakePulses(uint32_t seed, int count) {
  Rng rng; rng.Seed(seed * 2654435761u + 7u);
  std::vector<Pulse> p;
  int t = 500;
  for (int i = 0; i < count; ++i) {
    const int length = 200 + static_cast<int>(rng.Next() % 6000);        // 6 ms to 190 ms
    const int gap = 300 + static_cast<int>(rng.Next() % 12000);          // irregular spacing
    p.push_back({t, length});
    t += length + gap;
  }
  return p;
}

struct Wave { std::vector<uint8_t> high; std::vector<uint8_t> edge; };

static Wave Render(const std::vector<Pulse>& p, int samples) {
  Wave w; w.high.assign(samples, 0); w.edge.assign(samples, 0);
  for (size_t i = 0; i < p.size(); ++i) {
    for (int k = 0; k < p[i].length && p[i].start + k < samples; ++k) w.high[p[i].start + k] = 1;
    if (p[i].start < samples) w.edge[p[i].start] = 1;
  }
  return w;
}

// Runs the router and returns, per channel, the output as a bit per sample.
static std::vector<std::vector<uint8_t> > Run(const PassRoute& route, const Wave& a, const Wave& b,
                                              const uint32_t* chance, int samples) {
  PassRouter router; router.Init();
  Rng rng; rng.Seed(99);
  std::vector<std::vector<uint8_t> > out(6, std::vector<uint8_t>(samples, 0));
  for (int i = 0; i < samples; ++i) {
    const uint8_t bits = router.Process(route, a.edge[i] != 0, a.high[i] != 0,
                                        b.edge[i] != 0, b.high[i] != 0, chance, &rng);
    for (int c = 0; c < 6; ++c) out[c][i] = (bits >> c) & 1;
  }
  return out;
}

// Every channel's output equals the wanted pulse train: same starts, same ends
// (a gate is never shorter than 2 ms).
static bool Follows(const std::vector<uint8_t>& out, const std::vector<Pulse>& want, int samples) {
  Wave w = Render(want, samples);
  for (int i = 0; i < samples; ++i) {
    if (out[i] != w.high[i]) return false;
  }
  return true;
}

static std::vector<Pulse> Quiet() { return std::vector<Pulse>(); }

static void TestFollowing() {
  const int samples = 400000;
  const std::vector<Pulse> pa = MakePulses(1, 25), pb = MakePulses(2, 25);
  const Wave wa = Render(pa, samples), wb = Render(pb, samples), none = Render(Quiet(), samples);
  uint32_t always[6] = {kPassAlways, kPassAlways, kPassAlways, kPassAlways, kPassAlways, kPassAlways};
  // Check every pulse is longer than the 2 ms minimum, so exact following is expected.
  for (size_t i = 0; i < pa.size(); ++i) CHECK(pa[i].length > static_cast<int>(kMinGateSamples), "test pulse too short");

  // A only: all six follow CLK:A exactly.
  std::vector<std::vector<uint8_t> > o = Run(RoutePass(true, true, false), wa, none, always, samples);
  for (int c = 0; c < 6; ++c) CHECK(Follows(o[c], pa, samples), "A only: channel %d does not follow CLK:A", c + 1);
  // A and B: ONE-THREE follow A, FOUR-SIX follow B.
  o = Run(RoutePass(true, true, true), wa, wb, always, samples);
  for (int c = 0; c < 3; ++c) CHECK(Follows(o[c], pa, samples), "A and B: channel %d does not follow CLK:A", c + 1);
  for (int c = 3; c < 6; ++c) CHECK(Follows(o[c], pb, samples), "A and B: channel %d does not follow CLK:B", c + 1);
  // B only: ONE-THREE silent, FOUR-SIX follow B.
  o = Run(RoutePass(true, false, true), none, wb, always, samples);
  for (int c = 0; c < 3; ++c) CHECK(Follows(o[c], Quiet(), samples), "B only: channel %d should be silent", c + 1);
  for (int c = 3; c < 6; ++c) CHECK(Follows(o[c], pb, samples), "B only: channel %d does not follow CLK:B", c + 1);
  // B only, with stray signal on the unpatched CLK:A: ONE-THREE stay silent.
  o = Run(RoutePass(true, false, true), wa, wb, always, samples);
  for (int c = 0; c < 3; ++c) CHECK(Follows(o[c], Quiet(), samples), "B only, stray A: channel %d should be silent", c + 1);
  for (int c = 3; c < 6; ++c) CHECK(Follows(o[c], pb, samples), "B only, stray A: channel %d does not follow CLK:B", c + 1);
  // Nothing patched, or not in orange mode: silent, whatever arrives.
  o = Run(RoutePass(true, false, false), wa, wb, always, samples);
  for (int c = 0; c < 6; ++c) CHECK(Follows(o[c], Quiet(), samples), "nothing patched: channel %d should be silent", c + 1);
  o = Run(RoutePass(false, true, true), wa, wb, always, samples);
  for (int c = 0; c < 6; ++c) CHECK(Follows(o[c], Quiet(), samples), "other mode: channel %d should be silent", c + 1);
}

// Each channel has its own chance.
static void TestChances() {
  const int samples = 3000000;
  const std::vector<Pulse> pa = MakePulses(3, 2000);
  const Wave wa = Render(pa, samples), none = Render(Quiet(), samples);
  uint32_t chance[6] = {kPassAlways, 0, kPassAlways / 2, 0, kPassAlways, kPassAlways / 4};
  std::vector<std::vector<uint8_t> > o = Run(RoutePass(true, true, false), wa, none, chance, samples);
  int rises[6];
  for (int c = 0; c < 6; ++c) {
    rises[c] = 0;
    for (int i = 1; i < samples; ++i) if (o[c][i] && !o[c][i - 1]) ++rises[c];
  }
  int total = 0; for (size_t i = 0; i < pa.size(); ++i) if (pa[i].start < samples) ++total;
  CHECK(rises[0] == total && rises[4] == total, "100%%: %d and %d of %d", rises[0], rises[4], total);
  CHECK(rises[1] == 0 && rises[3] == 0, "0%%: %d and %d", rises[1], rises[3]);
  CHECK(rises[2] > total * 0.45 && rises[2] < total * 0.55, "50%%: %d of %d", rises[2], total);
  CHECK(rises[5] > total * 0.20 && rises[5] < total * 0.30, "25%%: %d of %d", rises[5], total);
}

// Ratchet-heavy channels (more hits than steps) have a chance of 1: they pass all.
static void TestChanceOfRatchets() {
  EuclidChannel c;
  c.SetSteps(4); c.SetHits(12);
  CHECK(PassChance(&c) == kPassAlways, "ratchet channel passes everything");
  c.SetSteps(8); c.SetHits(2);
  CHECK(PassChance(&c) == kPassAlways / 4, "2 of 8 is a quarter");
}

// A very fast clock on any of the jacks loses pulses rather than make runt gaps.
static void TestFastClock() {
  const int samples = 200000;
  std::vector<Pulse> fast;
  for (int t = 100; t + 40 < samples; t += 70) fast.push_back({t, 35});
  const Wave wa = Render(fast, samples), none = Render(Quiet(), samples);
  uint32_t always[6] = {kPassAlways, kPassAlways, kPassAlways, kPassAlways, kPassAlways, kPassAlways};
  std::vector<std::vector<uint8_t> > o = Run(RoutePass(true, true, false), wa, none, always, samples);
  for (int c = 0; c < 6; ++c) {
    int low_run = 1 << 20;
    for (int i = 0; i < samples; ++i) {
      if (o[c][i] && (i == 0 || !o[c][i - 1])) CHECK(low_run >= static_cast<int>(kMinGapSamples), "channel %d: gap of only %d", c + 1, low_run);
      low_run = o[c][i] ? 0 : low_run + 1;
    }
  }
}

int main() {
  TestRouting();
  TestFollowing();
  TestChances();
  TestChanceOfRatchets();
  TestFastClock();
  printf("%d checks, %d failures\n", g_checks, g_failures);
  if (g_failures == 0) printf("ALL PASS ROUTER TESTS PASSED\n");
  return g_failures == 0 ? 0 : 1;
}
