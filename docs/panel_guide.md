# Hexaclid panel guide

Numbers match the numbered guide graphic. Controls are named as printed on the panel.

## Knobs

- **ONE to SIX:** fill amount per channel. Their alternate functions depend on which button you are holding.
- **SHIFT:** output shift, 0 to 5. Moves every pattern that many outputs along ONE to SIX and back to ONE. At 0 every pattern plays on its own jack.
- **Tempo or ratio (centre knob):** 30 to 300 BPM (135 at the centre) with no clock in. Clock ratio, /16 to X4, when CLK:A is patched. Hold BMODE/BTIME to change the CLK:B ratio.

## Buttons (hold and turn a channel knob)

- **STEPS:** steps per channel, 1 to 16.
- **ROTATE:** offsets the pattern 0 to 15 steps.
- **GATE:** gate length, 1% to 99% of a step.
- **RNDGATE:** random gate length, from the gate length setting up to 99% of the gap to the next hit.
- **PROB:** chance each hit plays, 0% to 100%.
- **BMODE/BTIME:**
  - Tap: CLK:B mode (LED green Independent, yellow Passthrough, red Reset).
  - Hold and turn a channel knob: fill CV depth.
  - Hold and turn the Tempo/Ratio knob: CLK:B ratio.
- **TAP/SWING:**
  - Tap: tap tempo.
  - Hold and turn a channel knob: swing for that channel, 0 (straight) to 100 (every second step delayed by half a step). The count follows the clock's steps, so channels with different step counts swing together.
  - After using a modifier, its LED glows brighter as a fill knob nears its value, then flashes and turns off when it catches.
  - Blinks once per save.

## Inputs

- **FILL (ONE to SIX):** +-5 V CV is summed with the channel's fill. +5 V adds up to the step count, -5 V takes away up to that many.
- **SHIFT:** CV added to the shift knob.
- **CLK:A:** clock A, drives outputs ONE to THREE.
- **CLK:B:** clock B, drives FOUR to SIX (mode set by BMODE).

## Outputs

- **CLOCK:** master clock out (follows CLK:A or the internal clock).
- **ONE to SIX:** the six channel outputs.

## CLK:B modes

With a cable in CLK:B:

- **Independent:** CLK:B clocks FOUR to SIX at its own tempo.
- **Passthrough:** FOUR to SIX stop playing patterns. Each CLK:B pulse is passed on to each of those outputs, or dropped, with a chance of fill divided by steps. A passed pulse follows the incoming gate.
- **Reset:** each CLK:B pulse restarts both groups, so the next tick plays step 1. FOUR to SIX follow CLK:A.

With nothing in CLK:B all three modes behave the same: FOUR to SIX follow CLK:A.

## Reset to default settings

Hold STEPS and ROTATE together for 5 seconds. The LEDs blink, go solid for the last second, then every LED flashes. Release early to cancel. Settings save by themselves 3 seconds after your last change.
