// Step scheduler: starts the gates of a step, including swing and ratchets.
//
// It replaces SwingDelay (swing.h) in the firmware and does the same job for a
// step that plays once. A step can now also play several times ("sub-hits",
// from a channel with more hits than steps, see EuclidChannel::SubhitCount()).
//
// A step of `count` sub-hits:
//   * The sub-hits are evenly spaced through the step.
//   * Swing delays the whole step, sub-hits included (odd steps only, by the
//     amount in swing.h). To keep every sub-hit inside its own step, the
//     sub-hits of a swung step are spaced over the time that is left after
//     the delay, so the last one still starts before the next step does.
//   * Probability is rolled for each sub-hit by the caller; `play_bits` says
//     which of them play (bit j = sub-hit j).
//   * The gate length percentage is a share of the sub-step, and the random
//     gate amount works within the sub-step too. (A step that plays once keeps
//     the old rule: the random amount may reach towards the channel's next
//     hit, `window_steps` steps away.)
//   * At fast tempos there is not room for every sub-hit: a sub-step is never
//     shorter than kMinSubSpan (4 ms: a 2 ms gate and a 2 ms gap), so a step
//     plays at most as many sub-hits as fit, evenly spaced.
//
// Usage, once per sample (before GateEngine::Process):
//   * for every channel whose step fires, call Schedule() (instead of Fire());
//   * call Process() to start the gates whose time has come.

#ifndef MARBLES_EUCLID_RATCHET_H_
#define MARBLES_EUCLID_RATCHET_H_

#include <stdint.h>

#include "marbles/euclid/euclid_channel.h"
#include "marbles/euclid/gate_engine.h"
#include "marbles/euclid/gate_length.h"
#include "marbles/euclid/rng.h"
#include "marbles/euclid/swing.h"

namespace marbles {
namespace euclid {

const int kMaxSubhits = 16;
const uint32_t kMinSubSpan = kMinGateSamples + kMinGapSamples;  // 4 ms

class StepScheduler {
 public:
  StepScheduler() { Init(); }

  void Init() {
    for (int c = 0; c < kNumChannels; ++c) {
      count_[c] = 0;
      next_[c] = 0;
      elapsed_[c] = 0;
    }
  }

  // How many sub-hits fit in a step of `interval` samples after a delay of
  // `delay` samples: at most `count`, at least 1.
  static int FittingSubhits(int count, float interval, uint32_t delay) {
    if (count > kMaxSubhits) count = kMaxSubhits;
    if (count < 1) return 1;
    const float room = interval - static_cast<float>(delay);
    const float fit = room / static_cast<float>(kMinSubSpan);
    const int max_n = fit < 1.0f ? 1 : static_cast<int>(fit);
    return count > max_n ? max_n : count;
  }

  // A step fires on `channel`. `count` (1 to kMaxSubhits) is how many times it
  // plays, `play_bits` which of them survived the probability rolls.
  // A sub-hit still waiting from the previous step is started first (the
  // others of that step are dropped), so a step is never lost.
  void Schedule(GateEngine* engine, int channel, uint32_t step_index,
                int swing, float interval, int count, uint32_t play_bits,
                int gate_pct, int random_pct, int window_steps, Rng* rng) {
    if (next_[channel] < count_[channel]) {
      engine->Fire(channel, length_[channel][next_[channel]]);
    }
    count_[channel] = 0;
    next_[channel] = 0;
    elapsed_[channel] = 0;

    const uint32_t delay =
        (step_index & 1) ? SwingDelay::DelaySamples(swing, interval) : 0;
    const int n = FittingSubhits(count, interval, delay);
    // A step that plays once is as long as a whole step whatever the delay
    // (as before); sub-hits share what is left after the delay.
    const float room = interval - static_cast<float>(delay);
    const float span = n == 1 ? interval : room / static_cast<float>(n);

    int kept = 0;
    for (int j = 0; j < n; ++j) {
      if (((play_bits >> j) & 1) == 0) continue;
      offset_[channel][kept] =
          delay + static_cast<uint32_t>(span * static_cast<float>(j));
      length_[channel][kept] = ComputeGateLength(
          static_cast<uint32_t>(span), gate_pct, random_pct, rng->Float01(),
          n == 1 ? window_steps : 1);
      ++kept;
    }
    count_[channel] = kept;
    // Whatever starts right now starts now; the rest waits for Process().
    while (next_[channel] < count_[channel] && offset_[channel][next_[channel]] == 0) {
      engine->Fire(channel, length_[channel][next_[channel]]);
      ++next_[channel];
    }
  }

  // Advance one sample: start the gates whose time has come.
  void Process(GateEngine* engine) {
    for (int c = 0; c < kNumChannels; ++c) {
      if (next_[c] >= count_[c]) continue;
      while (next_[c] < count_[c] && offset_[c][next_[c]] <= elapsed_[c]) {
        engine->Fire(c, length_[c][next_[c]]);
        ++next_[c];
      }
      ++elapsed_[c];
    }
  }

  // Forget every waiting gate (used together with GateEngine::CutAll()).
  void CutAll() {
    for (int c = 0; c < kNumChannels; ++c) {
      count_[c] = 0;
      next_[c] = 0;
    }
  }

  // True while sub-hits of the last step are still to be started.
  bool waiting(int channel) const { return next_[channel] < count_[channel]; }

 private:
  int count_[kNumChannels];       // sub-hits that play in the current step
  int next_[kNumChannels];        // the next one to start
  uint32_t elapsed_[kNumChannels];  // samples since the step was scheduled
  uint32_t offset_[kNumChannels][kMaxSubhits];  // start, in samples after the step
  uint32_t length_[kNumChannels][kMaxSubhits];
};

// One clock step of one channel, start to finish: how many times the pattern
// plays in this step, a probability roll for each of those, and the scheduling
// of the gates that survive. The firmware calls this, and so do the tests.
// `interval` is the group's step interval in samples.
inline void TickChannel(EuclidChannel* channel, StepScheduler* scheduler,
                        GateEngine* engine, Rng* rng, int index,
                        uint32_t step_index, float interval) {
  const int count = channel->SubhitCount(step_index);
  uint32_t play_bits = 0;
  for (int j = 0; j < count; ++j) {
    if (channel->Roll(rng->Next())) play_bits |= 1u << j;
  }
  if (play_bits == 0) return;
  scheduler->Schedule(engine, index, step_index, channel->swing_pct(), interval,
                      count, play_bits, channel->gate_pct(),
                      channel->random_pct(), channel->StepsToNextHit(step_index),
                      rng);
}

}  // namespace euclid
}  // namespace marbles

#endif  // MARBLES_EUCLID_RATCHET_H_
