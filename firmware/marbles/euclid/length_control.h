// The LENGTH knob. What it does depends on the situation:
//
//   I button held             sets the X group's ratio (/16 ... x4)
//   T clock patched           sets the T group's ratio
//   no T clock                sets the internal tempo (30 to 300 BPM)
//
// Nothing may jump when the meaning of the knob changes:
//   * After the I button is released, the T ratio stays where it was until the
//     knob passes through that ratio's position (pickup).
//   * Pressing I starts the X ratio the same way: the X ratio stays until the
//     knob reaches it.
//   * After a clock is unplugged, or a tempo is tapped, the tempo stays until
//     the knob passes through the position of that tempo (pickup), then the
//     knob takes over smoothly.
//   * After I is released with no T clock, the tempo stays the same way.
//   * While a knob waits to catch (after it has been turned), the output says
//     how close it is, for the LEDs: the TAP LED for tempo and T ratio, the
//     I LED for the X ratio.

#ifndef MARBLES_EUCLID_LENGTH_CONTROL_H_
#define MARBLES_EUCLID_LENGTH_CONTROL_H_

#include <stdint.h>

#include "marbles/euclid/knob_maps.h"

namespace marbles {
namespace euclid {

struct LengthOutput {
  bool tempo_changed;
  float bpm;
  bool t_ratio_changed;
  int t_ratio;
  bool x_ratio_changed;
  int x_ratio;
  // I held, X ratio knob turned but not yet at the stored ratio (I LED).
  bool x_waiting;
  float x_closeness;
  bool pickup_waiting;
  float pickup_closeness;
  bool pickup_caught;
};

static const float kLengthFadeRange = 0.5f;         // X ratio: knob distance over which the I LED fades
static const float kLengthPickupRange = 0.3f;       // tempo and T ratio: same for the TAP LED
static const float kLengthTempoCatch = 0.006f;      // knob distance from the tempo's position that counts as caught
static const float kLengthMoveThreshold = 0.03f;    // knob travel that takes the tempo back
static const float kLengthTempoStep = 0.003f;       // knob change that updates the tempo
// Tempo knob smoothing: small wobbles (electrical noise on the pot) are
// averaged away, so a knob left alone gives a perfectly steady tempo. A move
// bigger than kLengthTempoSnap passes straight through with no lag.
static const float kLengthTempoSmooth = 0.01f;
static const float kLengthTempoSnap = 0.01f;
static const float kLengthTempoEnd = 0.004f;
// After power-up the inputs (knob filter, jack detection) are still settling:
// for this many blocks (about half a second) nothing may lock the knobs.
static const int kLengthBootBlocks = 3200;

class LengthControl {
 public:
  LengthControl() { Init(); }

  void Init() {
    t_ratio_ = kUnityRatio;
    x_ratio_ = kUnityRatio;
    tempo_active_ = true;
    tempo_target_ = 0.5f;
    tempo_prev_ = 0.0f;
    tempo_lock_knob_ = 0.0f;
    tempo_moved_ = false;
    target_pending_ = false;
    held_bpm_ = kCentreBpm;
    t_moved_ = false;
    t_lock_knob_ = 0.0f;
    applied_knob_ = -1.0f;
    smooth_knob_ = -1.0f;
    previous_patched_ = false;
    previous_i_held_ = false;
    boot_blocks_ = 0;
    t_locked_ = false;
    x_locked_ = false;
    x_moved_ = false;
    press_knob_ = 0.0f;
    prev_pos_ = 0.0f;
  }

  // Call once at power-up: for the first moments the tempo (or T ratio) simply
  // follows the knob, and a jack that flickers while it is detected, a stray
  // first reading or a spurious tap cannot leave the tempo waiting to be caught.
  void StartBootGrace() { boot_blocks_ = kLengthBootBlocks; }

  // Start with a saved X ratio (before the first Update).
  void SetXRatio(int ratio) {
    x_ratio_ = (ratio < 0 || ratio >= kNumRatios) ? kUnityRatio : ratio;
  }

  int t_ratio() const { return t_ratio_; }
  int x_ratio() const { return x_ratio_; }

  // After a tap tempo: keep the tapped tempo (`bpm`) until the knob passes
  // through its position.
  void HoldTempo(float knob, float bpm) {
    LockTempo(knob);
    if (bpm > 0.0f) held_bpm_ = bpm;
    target_pending_ = false;
    tempo_target_ = TempoPosition(held_bpm_);
  }
  void HoldTempo(float knob) { HoldTempo(knob, 0.0f); }

  // Call once per block with the knob position (0 to 1), whether a T clock is
  // patched, whether the I button is held, and the tempo now in effect in BPM
  // (0 if unknown), which is what a knob that is waiting must catch.
  LengthOutput Update(float knob, bool t_patched, bool i_held,
                      float current_bpm = 0.0f) {
    LengthOutput out = LengthOutput();
    out.bpm = 0.0f;
    out.t_ratio = t_ratio_;
    out.x_ratio = x_ratio_;
    out.x_waiting = false;
    out.x_closeness = 0.0f;
    out.pickup_waiting = false;
    out.pickup_closeness = 0.0f;
    out.pickup_caught = false;
    if (target_pending_ && current_bpm >= 1.0f && current_bpm < 100000.0f) {
      held_bpm_ = current_bpm;
      tempo_target_ = TempoPosition(held_bpm_);
      target_pending_ = false;
    }

    if (boot_blocks_ > 0) {
      --boot_blocks_;
      if (!tempo_active_) applied_knob_ = -1.0f;  // re-apply the knob's tempo
      tempo_active_ = true;
      tempo_moved_ = false;
      target_pending_ = false;
      t_locked_ = false;
      t_moved_ = false;
      if (previous_patched_ != t_patched) applied_knob_ = -1.0f;  // re-apply
      if (!t_patched) {
        previous_patched_ = false;
        // No clock: the T clock runs at the tempo itself (x1), not at a
        // division picked up while the jack detection was still settling.
        if (t_ratio_ != kUnityRatio) {
          t_ratio_ = kUnityRatio;
          out.t_ratio_changed = true;
          out.t_ratio = t_ratio_;
        }
      }
    }
    // A clock was just unplugged: keep its tempo until the knob is moved.
    if (previous_patched_ && !t_patched) {
      LockTempo(knob);
      target_pending_ = true;  // its tempo is read on the next block
    }
    // A clock was just plugged in: the ratio follows the knob straight away.
    if (!previous_patched_ && t_patched) {
      t_locked_ = false;
      t_moved_ = false;
    }
    previous_patched_ = t_patched;

    if (i_held) {
      if (!previous_i_held_) {
        x_locked_ = true;
        x_moved_ = false;
        press_knob_ = knob;
        prev_pos_ = knob;
      }
      EditXRatio(knob, &out);
    } else {
      if (previous_i_held_) {
        // Released: whatever the knob now means must not jump.
        if (t_patched) {
          t_locked_ = true;
          t_moved_ = false;
          t_lock_knob_ = knob;
          prev_pos_ = knob;
        } else {
          LockTempo(knob);
          if (current_bpm >= 1.0f && current_bpm < 100000.0f) {
            held_bpm_ = current_bpm;
            tempo_target_ = TempoPosition(held_bpm_);
          } else {
            tempo_target_ = TempoPosition(held_bpm_);
          }
          target_pending_ = false;
        }
      }
      if (t_patched) {
        FollowTRatio(knob, &out);
      } else {
        FollowTempo(knob, &out);
      }
    }
    previous_i_held_ = i_held;
    return out;
  }

 private:
  // The tempo stops following the knob until it is caught again.
  void LockTempo(float knob) {
    tempo_active_ = false;
    tempo_moved_ = false;
    tempo_lock_knob_ = knob;
    tempo_prev_ = knob;
    smooth_knob_ = knob;
    tempo_target_ = TempoPosition(held_bpm_);
  }

  static float Closeness(float distance, float range) {
    if (distance < 0.0f) distance = -distance;
    if (distance > range) distance = range;
    return 1.0f - distance / range;
  }

  static float Target(int ratio) { return static_cast<float>(ratio) / 10.0f; }

  // True once the knob is inside the zone of `ratio` (the same test that
  // decides whether the ratio would change, so catching can never move it),
  // or has passed through it since the last call.
  bool Caught(float knob, int ratio) const {
    if (RatioIndex(knob, ratio) == ratio) return true;
    const float target = Target(ratio);
    return (prev_pos_ - target) * (knob - target) < 0.0f;
  }

  void EditXRatio(float knob, LengthOutput* out) {
    if (x_locked_ && Caught(knob, x_ratio_)) x_locked_ = false;
    float moved = knob - press_knob_;
    if (moved < 0.0f) moved = -moved;
    if (moved > kLengthMoveThreshold) x_moved_ = true;
    if (x_locked_ && x_moved_) {
      out->x_waiting = true;
      out->x_closeness = Closeness(knob - Target(x_ratio_), kLengthFadeRange);
    }
    prev_pos_ = knob;
    if (!x_locked_) {
      const int index = RatioIndex(knob, x_ratio_);
      if (index != x_ratio_) {
        x_ratio_ = index;
        out->x_ratio_changed = true;
        out->x_ratio = index;
      }
    }
  }

  void FollowTRatio(float knob, LengthOutput* out) {
    float moved = knob - t_lock_knob_;
    if (moved < 0.0f) moved = -moved;
    if (moved > kLengthMoveThreshold) t_moved_ = true;
    if (t_locked_ && Caught(knob, t_ratio_)) {
      t_locked_ = false;
      if (t_moved_) out->pickup_caught = true;
    }
    if (t_locked_ && t_moved_) {
      out->pickup_waiting = true;
      out->pickup_closeness = Closeness(knob - Target(t_ratio_), kLengthPickupRange);
    }
    prev_pos_ = knob;
    if (!t_locked_) {
      const int index = RatioIndex(knob, t_ratio_);
      if (index != t_ratio_) {
        t_ratio_ = index;
        out->t_ratio_changed = true;
        out->t_ratio = index;
      }
    }
  }

  void FollowTempo(float knob, LengthOutput* out) {
    SmoothKnob(knob);
    if (!tempo_active_) {
      float moved = smooth_knob_ - tempo_lock_knob_;
      if (moved < 0.0f) moved = -moved;
      if (moved > kLengthMoveThreshold) tempo_moved_ = true;
      // Caught: the knob is at the held tempo's position, or has passed
      // through it. (Not before the knob has been turned, so a tapped tempo is
      // never replaced just because the knob happens to be near it.)
      bool caught = false;
      if (tempo_moved_ && !target_pending_) {
        float dist = smooth_knob_ - tempo_target_;
        if (dist < 0.0f) dist = -dist;
        caught = dist <= kLengthTempoCatch ||
            (tempo_prev_ - tempo_target_) * (smooth_knob_ - tempo_target_) < 0.0f ||
            (tempo_target_ == 0.5f && smooth_knob_ > 0.48f && smooth_knob_ < 0.52f);
      }
      if (caught) {
        tempo_active_ = true;
        out->pickup_caught = true;
        if (t_ratio_ != kUnityRatio) {
          t_ratio_ = kUnityRatio;
          out->t_ratio_changed = true;
          out->t_ratio = t_ratio_;
        }
        applied_knob_ = -1.0f;
      } else if (tempo_moved_ && !target_pending_) {
        out->pickup_waiting = true;
        out->pickup_closeness = Closeness(smooth_knob_ - tempo_target_, kLengthPickupRange);
      }
      tempo_prev_ = smooth_knob_;
    }
    if (tempo_active_) {
      // The very ends of the knob count as the ends (30 and 300 BPM exactly).
      float eff = smooth_knob_;
      // Once there, it takes a clear move to leave (a pot read at its end stop
      // wobbles one way only, because readings cannot go below 0 or above 1).
      const float high_end = applied_knob_ == 1.0f ? 3.0f * kLengthTempoEnd : kLengthTempoEnd;
      const float low_end = applied_knob_ == 0.0f ? 3.0f * kLengthTempoEnd : kLengthTempoEnd;
      if (eff > 1.0f - high_end) eff = 1.0f;
      if (eff < low_end) eff = 0.0f;
      float step = eff - applied_knob_;
      if (step < 0.0f) step = -step;
      if (step > kLengthTempoStep ||
          (eff != applied_knob_ && (eff == 0.0f || eff == 1.0f))) {
        applied_knob_ = eff;
        out->tempo_changed = true;
        out->bpm = TempoBpm(eff);
        held_bpm_ = out->bpm;
      }
    }
  }

  void SmoothKnob(float knob) {
    float d = knob - smooth_knob_;
    if (smooth_knob_ < 0.0f || d > kLengthTempoSnap || d < -kLengthTempoSnap) {
      smooth_knob_ = knob;  // first reading, or a real move: no lag
    } else {
      smooth_knob_ += kLengthTempoSmooth * d;
    }
  }

  float smooth_knob_;
  int boot_blocks_;
  int t_ratio_;
  int x_ratio_;
  bool tempo_active_;
  float tempo_target_;     // knob position of the held tempo
  float tempo_prev_;
  float tempo_lock_knob_;  // where the knob was when the tempo was locked
  bool tempo_moved_;       // the knob has been turned since
  bool target_pending_;    // the held tempo is read on the next block
  float held_bpm_;         // the tempo in effect
  bool t_moved_;
  float t_lock_knob_;
  float applied_knob_;
  bool previous_patched_;
  bool previous_i_held_;
  bool t_locked_;
  bool x_locked_;
  bool x_moved_;
  float press_knob_;
  float prev_pos_;
};

}  // namespace euclid
}  // namespace marbles

#endif  // MARBLES_EUCLID_LENGTH_CONTROL_H_
