// One Euclidean channel: its settings, its pattern, and the decision of
// whether a given clock step fires.
//
// With more hits than steps (ratchets) every step plays and the extra hits
// are spread evenly over the steps (see SubhitCount()).
//
// Settings changed by the user are only staged. They are committed (and the
// pattern rebuilt) at the next clock tick, so a pattern never changes in the
// middle of a step.

#ifndef MARBLES_EUCLID_EUCLID_CHANNEL_H_
#define MARBLES_EUCLID_EUCLID_CHANNEL_H_

#include <stdint.h>

#include "marbles/euclid/euclid_pattern.h"

namespace marbles {
namespace euclid {

class EuclidChannel {
 public:
  EuclidChannel() { Init(); }

  void Init() {
    steps_ = 16;
    hits_ = 4;
    rotation_ = 0;
    gate_pct_ = 50;
    random_pct_ = 0;
    probability_pct_ = 100;
    swing_pct_ = 0;
    staged_steps_ = steps_;
    staged_hits_ = hits_;
    staged_rotation_ = rotation_;
    dirty_ = true;
    mask_ = 0;
    extra_mask_ = 0;
    base_ = 0;
    Commit();
  }

  // Pattern settings (staged until the next tick).
  void SetSteps(int steps) {
    staged_steps_ = Clamp(steps, kMinSteps, kMaxSteps);
    dirty_ = true;
  }
  void SetHits(int hits) {
    staged_hits_ = Clamp(hits, 0, kMaxSteps);
    dirty_ = true;
  }
  void SetRotation(int rotation) {
    staged_rotation_ = Clamp(rotation, 0, kMaxSteps - 1);
    dirty_ = true;
  }

  // Gate and probability settings (take effect immediately: they do not
  // change the pattern).
  void set_gate_pct(int pct) { gate_pct_ = Clamp(pct, 1, 99); }
  void set_random_pct(int pct) { random_pct_ = Clamp(pct, 0, 100); }
  void set_probability_pct(int pct) { probability_pct_ = Clamp(pct, 0, 100); }
  // Swing, 0 (straight) to 100 (see swing.h). Applied by the caller, not here.
  void set_swing_pct(int pct) { swing_pct_ = Clamp(pct, 0, 100); }

  // Apply staged pattern settings now instead of at the next tick. Used for
  // a channel that is not being ticked (the X channels in pass-through mode)
  // so that hits() and steps() still follow the knobs.
  void Refresh() {
    if (dirty_) Commit();
  }

  int steps() const { return steps_; }
  int hits() const { return hits_; }
  int rotation() const { return rotation_; }
  int gate_pct() const { return gate_pct_; }
  int random_pct() const { return random_pct_; }
  int probability_pct() const { return probability_pct_; }
  int swing_pct() const { return swing_pct_; }
  uint32_t mask() const { return mask_; }

  // Steps from `group_step` to the next hit of the pattern as it stands now
  // (1 for a hit on the very next step; a lone hit is `steps` away from
  // itself). Probability is ignored: it is about the pattern, not the dice.
  // Call after Tick() so staged changes are already in.
  int StepsToNextHit(uint32_t group_step) const {
    const int position = static_cast<int>(group_step % static_cast<uint32_t>(steps_));
    for (int k = 1; k <= steps_; ++k) {
      if (PatternHit(mask_, (position + k) % steps_)) return k;
    }
    return 1;  // no hits at all: nothing to measure against
  }

  // How many times the pattern plays within the step `group_step` (before
  // probability): 0 or 1 when hits <= steps; with more hits than steps every
  // step plays and the extra hits are spread evenly over the steps, so a step
  // plays hits / steps times, one more on `hits % steps` evenly spread steps.
  // Applies staged settings first, like Tick().
  int SubhitCount(uint32_t group_step) {
    if (dirty_) Commit();
    const int position = static_cast<int>(group_step % static_cast<uint32_t>(steps_));
    if (hits_ <= steps_) return PatternHit(mask_, position) ? 1 : 0;
    return base_ + (PatternHit(extra_mask_, position) ? 1 : 0);
  }

  // One probability roll for one sub-hit. `random` is a uniform 32-bit random
  // number. True if that sub-hit plays.
  bool Roll(uint32_t random) const {
    if (probability_pct_ >= 100) return true;
    if (probability_pct_ <= 0) return false;
    // random scaled to 0..99 without bias worth caring about at 32 bits.
    const uint32_t roll = static_cast<uint32_t>(
        (static_cast<uint64_t>(random) * 100) >> 32);
    return roll < static_cast<uint32_t>(probability_pct_);
  }

  // Call once per clock tick of the channel's group. `group_step` is the
  // group's free-running step counter. `random` is a uniform 32-bit random
  // number. Returns true if the gate should fire.
  bool Tick(uint32_t group_step, uint32_t random) {
    if (dirty_) Commit();
    const int position = static_cast<int>(group_step % static_cast<uint32_t>(steps_));
    if (!PatternHit(mask_, position)) return false;
    return Roll(random);
  }

 private:
  static int Clamp(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
  }

  void Commit() {
    steps_ = staged_steps_;
    // Hits may exceed the step count (ratchets): up to kMaxSteps whatever the
    // pattern length.
    hits_ = staged_hits_;
    rotation_ = staged_rotation_ % steps_;
    if (hits_ <= steps_) {
      // The ordinary Euclidean pattern: a step plays once or not at all.
      mask_ = BuildPattern(hits_, steps_, rotation_);
      extra_mask_ = 0;
      base_ = 0;
    } else {
      // Every step plays at least `base_` times; `hits % steps` of them,
      // evenly spread (and rotated like any pattern), play once more.
      base_ = hits_ / steps_;
      extra_mask_ = BuildPattern(hits_ % steps_, steps_, rotation_);
      mask_ = BuildPattern(steps_, steps_, rotation_);
    }
    dirty_ = false;
  }

  int steps_;
  int hits_;
  int rotation_;
  int gate_pct_;
  int random_pct_;
  int probability_pct_;
  int swing_pct_;

  int staged_steps_;
  int staged_hits_;
  int staged_rotation_;
  bool dirty_;
  uint32_t mask_;        // steps that play at least once
  uint32_t extra_mask_;  // with hits > steps: steps that play base_ + 1 times
  int base_;             // with hits > steps: times every step plays at least
};

}  // namespace euclid
}  // namespace marbles

#endif  // MARBLES_EUCLID_EUCLID_CHANNEL_H_
