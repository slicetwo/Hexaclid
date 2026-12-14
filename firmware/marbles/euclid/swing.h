// Swing: every second step of a group's clock is delayed a little, per channel.
//
// "Every second step" counts the group's clock steps (the step counter that
// the clock manager keeps), not the pattern's own steps, so channels with
// different step counts swing against the same grid. Even steps (0, 2, 4...)
// are never delayed; odd steps are.
//
// A channel's swing setting is 0 to 100. 0 is straight: nothing is delayed and
// the gate starts on the same sample as it would without this class. 100 is the
// most: an odd step is delayed by half a step interval (the second step of each
// pair lands at 75 percent of the pair). In between it is linear.
//
// The delay is taken from the measured step interval, so it follows an external
// clock without having to predict it. Because it is never more than half an
// interval, a delayed gate always starts before the next step.
//
// Usage, once per sample (before GateEngine::Process):
//   * for every channel whose step fires, call Schedule() instead of Fire();
//   * call Process() to start the gates whose delay has run out.

#ifndef MARBLES_EUCLID_SWING_H_
#define MARBLES_EUCLID_SWING_H_

#include <stdint.h>

#include "marbles/euclid/gate_engine.h"

namespace marbles {
namespace euclid {

const int kMaxSwing = 100;

class SwingDelay {
 public:
  SwingDelay() { Init(); }

  void Init() {
    for (int c = 0; c < kNumChannels; ++c) {
      countdown_[c] = 0;
      length_[c] = 0;
    }
  }

  // How many samples an odd step is delayed by: `swing` (0 to 100) of half the
  // step interval (in samples). Values above 100 count as 100.
  static uint32_t DelaySamples(int swing, float interval) {
    if (swing <= 0 || interval <= 0.0f) return 0;
    if (swing > kMaxSwing) swing = kMaxSwing;
    return static_cast<uint32_t>(
        interval * 0.5f * static_cast<float>(swing) * 0.01f);
  }

  // A step fires on `channel`: start its gate now (even steps, or no swing), or
  // after the swing delay (odd steps). A gate still waiting from the previous
  // step is started first, so none is ever lost.
  void Schedule(GateEngine* engine, int channel, uint32_t step_index,
                int swing, float interval, uint32_t length) {
    if (countdown_[channel] > 0) {
      engine->Fire(channel, length_[channel]);
      countdown_[channel] = 0;
    }
    const uint32_t delay =
        (step_index & 1) ? DelaySamples(swing, interval) : 0;
    if (delay == 0) {
      engine->Fire(channel, length);
    } else {
      countdown_[channel] = delay + 1;  // Process() runs on this same sample
      length_[channel] = length;
    }
  }

  // Advance one sample: start the gates whose delay has run out.
  void Process(GateEngine* engine) {
    for (int c = 0; c < kNumChannels; ++c) {
      if (countdown_[c] > 0 && --countdown_[c] == 0) {
        engine->Fire(c, length_[c]);
      }
    }
  }

  // Forget every waiting gate (used together with GateEngine::CutAll()).
  void CutAll() {
    for (int c = 0; c < kNumChannels; ++c) countdown_[c] = 0;
  }

  bool waiting(int channel) const { return countdown_[channel] > 0; }

 private:
  uint32_t countdown_[kNumChannels];
  uint32_t length_[kNumChannels];
};

}  // namespace euclid
}  // namespace marbles

#endif  // MARBLES_EUCLID_SWING_H_
