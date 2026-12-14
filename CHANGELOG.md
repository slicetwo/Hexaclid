# Changelog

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
