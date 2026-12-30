// X clock mode 2: probability pass-through.
//
// Each X output looks at the incoming X clock. At every rising edge it decides,
// with that channel's chance, whether to pass the pulse. A passed pulse follows
// the incoming gate (the output stays high while the input is high), but is
// never shorter than kMinGateSamples (2 ms). After a pulse there is always at
// least kMinGapSamples of low before the next one, so a very fast input can
// lose pulses but never produces runt gaps. There is no pattern, so irregular
// clocks work.
//
// Bits: bit 0 is X1, bit 1 is X2, bit 2 is X3.

#ifndef MARBLES_EUCLID_PASS_THROUGH_H_
#define MARBLES_EUCLID_PASS_THROUGH_H_

#include <stdint.h>

#include "marbles/euclid/euclid_channel.h"
#include "marbles/euclid/gate_length.h"
#include "marbles/euclid/rng.h"

namespace marbles {
namespace euclid {

const int kNumPassChannels = 3;
const uint32_t kPassAlways = 65536;  // chance scale: 0 = never, 65536 = always

// The chance that a pulse passes on a channel: hits / steps. The channel is
// refreshed first because, in pass-through mode, it is never ticked, so its
// staged knob settings would otherwise never be applied.
inline uint32_t PassChance(EuclidChannel* channel) {
  channel->Refresh();
  // More hits than steps (ratchets) is simply "always" for a passed pulse.
  const int hits = channel->hits() > channel->steps() ? channel->steps()
                                                       : channel->hits();
  return static_cast<uint32_t>(hits) * kPassAlways /
         static_cast<uint32_t>(channel->steps());
}

class PassThrough {
 public:
  PassThrough() { Init(); }

  void Init() {
    for (int c = 0; c < kNumPassChannels; ++c) {
      high_[c] = false;
      hold_[c] = 0;
      low_run_[c] = kMinGapSamples;
    }
  }

  // End every pulse now (used when the output shuffle changes).
  void CutAll() {
    for (int c = 0; c < kNumPassChannels; ++c) {
      high_[c] = false;
      hold_[c] = 0;
      low_run_[c] = 0;
    }
  }

  // Once per sample. `chance[c]` is 0 to kPassAlways. When `enabled` is false
  // all outputs are low. Returns the output bits.
  uint8_t Process(bool edge, bool input_high, bool enabled,
                  const uint32_t* chance, Rng* rng) {
    uint8_t out = 0;
    for (int c = 0; c < kNumPassChannels; ++c) {
      if (!enabled) {
        high_[c] = false;
        hold_[c] = 0;
        low_run_[c] = kMinGapSamples;
        continue;
      }
      if (edge && !high_[c] && low_run_[c] >= kMinGapSamples) {
        bool pass = chance[c] >= kPassAlways;
        if (!pass && chance[c] > 0) pass = (rng->Next() >> 16) < chance[c];
        if (pass) {
          high_[c] = true;
          hold_[c] = kMinGateSamples;
        }
      }
      if (high_[c]) {
        if (hold_[c] > 0) {
          --hold_[c];
        } else if (!input_high) {
          high_[c] = false;
          low_run_[c] = 0;
        }
      }
      if (high_[c]) {
        out |= static_cast<uint8_t>(1 << c);
      } else if (low_run_[c] < 0xffff) {
        ++low_run_[c];
      }
    }
    return out;
  }

 private:
  bool high_[kNumPassChannels];
  uint32_t hold_[kNumPassChannels];
  uint32_t low_run_[kNumPassChannels];
};

// Where the orange mode (X_MODE_PASS) takes its pulses from.
//   CLK:A patched:            channels 1-3 pass CLK:A.
//   CLK:B patched:            channels 4-6 pass CLK:B.
//   only CLK:A patched:       channels 4-6 pass CLK:A as well.
//   only CLK:B patched:       channels 1-3 play their patterns (internal clock).
//   neither patched:          every channel plays its pattern.
struct PassRoute {
  bool t_on;       // channels 1-3 pass a pulse input (always CLK:A)
  bool x_on;       // channels 4-6 pass a pulse input
  bool x_from_a;   // channels 4-6 take CLK:A (CLK:B is not patched)
  bool operator==(const PassRoute& o) const {
    return t_on == o.t_on && x_on == o.x_on && x_from_a == o.x_from_a;
  }
  bool operator!=(const PassRoute& o) const { return !(*this == o); }
};

inline PassRoute RoutePass(bool pass_mode, bool a_patched, bool b_patched) {
  PassRoute r;
  r.t_on = pass_mode && a_patched;
  r.x_on = pass_mode && (a_patched || b_patched);
  r.x_from_a = !b_patched;
  return r;
}

// Six pass-through channels: ONE to THREE (bits 0-2) and FOUR to SIX (bits 3-5).
class PassRouter {
 public:
  void Init() { t_.Init(); x_.Init(); }
  void CutAll() { t_.CutAll(); x_.CutAll(); }

  // Once per sample. `chance` holds the six channels' chances.
  uint8_t Process(const PassRoute& route,
                  bool a_edge, bool a_high, bool b_edge, bool b_high,
                  const uint32_t* chance, Rng* rng) {
    const uint8_t t = t_.Process(a_edge, a_high, route.t_on, chance, rng);
    const uint8_t x = x_.Process(route.x_from_a ? a_edge : b_edge,
                                 route.x_from_a ? a_high : b_high,
                                 route.x_on, chance + kNumPassChannels, rng);
    return static_cast<uint8_t>(t | (x << kNumPassChannels));
  }

 private:
  PassThrough t_;
  PassThrough x_;
};

}  // namespace euclid
}  // namespace marbles

#endif  // MARBLES_EUCLID_PASS_THROUGH_H_
