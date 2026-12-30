# Changelog

## v0.2.3

Firmware stages 26 to 30, plus a panel label update. The settings format is unchanged, so saved patterns carry over and you can go back to v0.2.2.

- **Ratchets.** The hits knob now goes from 0 to 16 on every pattern length. With more hits than steps, the extra hits are packed into the steps as repeats (3 steps with 7 hits gives 2, 2 and 3 hits per step, spread by the same Euclidean rule). Gate length, random gate length, probability (each repeat rolls on its own) and swing all apply. Swing delays the whole step, repeats included. Repeats closer than about 4 ms are dropped so every gate stays clean.
- **Hits knob LED blips** are shorter (75 ms) and the landmarks no longer depend on the step count: 4 and 12 hits show both LEDs at medium for 300 ms, 8 hits shows both at full for 500 ms, on every pattern length.
- **Steps page LEDs.** While you hold STEPS and turn a knob, the LEDs show the value until you let go: odd counts light STEPS, even counts light ROTATE, and 4, 8 and 12 light both.
- **Knobs meet in the middle.** The steps and rotation knobs now land on 8 at noon, the same place as 8 hits, and every other value (gate, random, probability, fill depth, swing) sits at its middle at noon.
- **Orange mode (Passthrough) now covers all six channels.** Orange applies a chance (fill divided by steps) to incoming clocks and passes each pulse with its own timing and gate length:
  - CLK:A only: ONE to SIX all pass CLK:A.
  - CLK:A and CLK:B: ONE to THREE pass CLK:A, FOUR to SIX pass CLK:B.
  - CLK:B only: FOUR to SIX pass CLK:B, ONE to THREE play their patterns on the internal clock.
  - Nothing patched: patterns, as before.
  - Patching or unplugging a clock cuts every gate cleanly. CLK:A still sets the tempo or ratio when it is patched. A channel with more hits than steps passes every pulse.
- **Panel labels** (not yet ordered): the CLK:B mode button is now MODE (in a box under FIVE, with a line to the button), with CVDPTH (fill CV depth) and B÷x (CLK:B ratio) printed under it. GATE, PROB, RNDGATE, SWING, MODE, CVDPTH and B÷x are 15 percent larger.
- Tests: new ratchet and pass-router suites; every suite also passes under address and undefined-behaviour sanitizers.

## v0.2.2

Firmware stages 21 to 25. The settings format is unchanged, so saved patterns carry over and you can go back to v0.2.1.

- Tempo knob pickup: after a tap tempo, unplugging a clock, or letting go of BMODE, the tempo no longer jumps when you touch the knob. It holds until you turn the knob to it, then follows. With a clock patched, the ratio works the same way.
- TAP LED shows the pickup: it glows brighter as the tempo knob nears the held tempo and flashes green when it catches.
- BMODE LED fades red, orange, yellow, green as you set the CLK:B ratio, like the other buttons.
- Value knobs with up to 16 values (hits, steps, rotation) hold a little softer, so each value is wider and easier to land on. Gate and probability keep the firmer hold.
- New hits-knob LED blips: each time a hits knob moves to a new value, STEPS blips for an odd count and ROTATE for an even count. Both flash, for longer, at half the pattern length (8 of 16), so the middle is easy to land on.
- Power-up fix: for the first half second the tempo simply follows the knob, so a flickering clock-jack reading at power-up can no longer leave the tempo stuck waiting, or CLK:A on a clock division, until you move a knob.
- Tests: new checks for the pickup, the LED blips and the power-up behaviour; every suite also passes under address and undefined-behaviour sanitizers.
- Panel guide: LED FEEDBACK card added.

## v0.2.1

Firmware stage 20: a noise-hardening pass after a full audit. No new features, and the settings format is unchanged, so saved patterns carry over and you can go back to v0.2.0.

- Tempo knob: electrical noise on the pot can no longer make the tempo wander. Small wobble is averaged away, real moves pass straight through, and the ends give exactly 30 and 300 BPM.
- Fill CV: a steady CV sitting near the boundary between two hit counts no longer flickers between them.
- Value knobs (hits, steps, rotation, gate, random, probability, swing): a knob resting between two values stays put (hysteresis 0.7 to 0.8 of a value). Landing on 8 hits of 16 is as easy as before.
- Tests: new noise test suite; every suite also passes under address and undefined-behaviour sanitizers.

## v0.2.0

Firmware stage 19 and a panel update.

- New: swing per channel. Hold TAP and turn a channel knob (0 is straight, 100 delays every second step by half a step). It follows the clock's steps, so channels with different step counts swing together. Swing is saved with the other settings. Settings saved by earlier versions still load, with swing at 0.
- Panel: SWING label added under TAP.
- Tests: 155,005 new checks for swing; all earlier tests still pass.

## v0.1.1

Panel and docs only. The firmware is unchanged (stage 18).

- Renamed SHUFFLE to SHIFT on the panel (knob and CV jack), because the knob moves every pattern along the outputs and does not randomise anything.
- Renamed the master clock output label from CLK to CLOCK.
- Panel guide image added to the README.

## v0.1.0

First public release, firmware stage 18.

- Six-channel Euclidean sequencer, 1 to 16 steps, fill, rotation, gate length, random gate length, probability.
- FILL CV on every channel, shuffle, two clock groups with ratios, internal clock and tap tempo.
- CLK:B modes: Independent, Passthrough, Reset.
- Automatic settings save, reset to default settings gesture, TAP LED pickup indicator.
- Barlow Condensed front panel artwork (not yet ordered or fitted).
