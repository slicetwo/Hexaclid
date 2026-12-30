# Hexaclid panel guide

Numbers match the numbered guide graphic. Controls are named as printed on the panel.

## Knobs

- **ONE to SIX:** fill amount per channel. Their alternate functions depend on which button you are holding.
- **SHIFT:** output shift, 0 to 5. Moves every pattern that many outputs along ONE to SIX and back to ONE. At 0 every pattern plays on its own jack.
- **Tempo or ratio (centre knob):** 30 to 300 BPM (135 at the centre) with no clock in. Clock ratio, /16 to X4, when CLK:A is patched. Hold MODE and turn this knob (printed B÷x) to change the CLK:B ratio. After a tap tempo, unplugging a clock or letting go of MODE, the tempo (or ratio) holds until you turn the knob to it.

## Hits and ratchets

Each channel knob sets the fill: 0 to 16 hits. With **more hits than steps** the extra hits become ratchets: repeats packed into the steps. 3 steps with 7 hits gives one step with 3 hits and two with 2, placed by the same Euclidean rule as everything else, so rotation moves them. Gate length is the share of each repeat, probability rolls separately for every repeat, and swing delays the whole step with its repeats. Repeats closer than about 4 ms are dropped so every gate stays clean.

## Buttons (hold and turn a channel knob)

- **STEPS:** steps per channel, 1 to 16 (8 at noon).
- **ROTATE:** offsets the pattern from 0 up to one less than the step count (the knob's noon is 8 on a 16-step pattern).
- **GATE:** gate length, 1% to 99% of a step.
- **RNDGATE:** random gate length, from the gate length setting up to 99% of the gap to the next hit.
- **PROB:** chance each hit plays, 0% to 100%.
- **MODE:**
  - Tap: clock mode (LED green Independent, yellow or orange Passthrough, red Reset).
  - Hold and turn a channel knob (printed CVDPTH): fill CV depth.
  - Hold and turn the Tempo/Ratio knob (printed B÷x): CLK:B ratio.
- **TAP/SWING:**
  - Tap: tap tempo.
  - Hold and turn a channel knob: swing for that channel, 0 (straight) to 100 (every second step delayed by half a step). The count follows the clock's steps, so channels with different step counts swing together.
  - After using a modifier, its LED glows brighter as a fill knob nears its value, then flashes and turns off when it catches. The same goes for the tempo knob when it is holding a tempo.
  - Blinks once per save.

## LED feedback

- **Turning a channel knob (STEPS and ROTATE LEDs):** each time the knob moves to a new hit count, one LED blips (75 ms). STEPS for an odd count, ROTATE for an even count. The landmarks are the same on every pattern length: 4 and 12 hits light both LEDs at medium for 300 ms, and 8 hits lights both at full for 500 ms.
- **Steps page (hold STEPS, turn a channel knob):** once the knob has moved, the LEDs show the step count until you let go of STEPS: odd lights STEPS, even lights ROTATE, 4, 8 and 12 light both.
- **Noon:** every knob's middle value sits at noon: 8 hits, 8 steps, 8 of 16 rotation, 50 for gate, random gate, probability, fill depth and swing.
- **Tempo and ratio pickup (TAP LED):** brighter as the tempo knob nears the held tempo, a green flash when it catches.
- **Fill CV depth and CLK:B ratio (MODE LED):** while you hold MODE, the LED fades red, orange, yellow, then green as the knob nears its stored value.
- **At power-up (MODE LED, first 6 seconds):** steady green, nothing saved yet. Steady yellow, saved settings loaded. Slow yellow blink, storage was cleaned and your settings kept. Steady red, saving is off. Fast red blink, no room to save.

## Inputs

- **FILL (ONE to SIX):** +-5 V CV is summed with the channel's fill. +5 V adds up to the step count, -5 V takes away up to that many.
- **SHIFT:** CV added to the shift knob.
- **CLK:A:** clock A, drives outputs ONE to THREE (and FOUR to SIX too in orange mode with CLK:B empty).
- **CLK:B:** clock B, drives FOUR to SIX (mode set by MODE).

## Outputs

- **CLOCK:** master clock out (follows CLK:A or the internal clock).
- **ONE to SIX:** the six channel outputs.

## Clock modes (MODE button)

- **Independent (green):** CLK:A clocks ONE to THREE and CLK:B clocks FOUR to SIX at its own tempo. With nothing in CLK:B, FOUR to SIX follow CLK:A.
- **Passthrough (orange or yellow):** incoming clocks are passed to the outputs instead of playing patterns, each pulse with a chance of fill divided by steps, keeping its exact timing and gate length. A channel with more hits than steps passes every pulse. Which channels pass what depends on the jacks:

| Patched | ONE to THREE | FOUR to SIX |
| --- | --- | --- |
| CLK:A only | pass CLK:A | pass CLK:A |
| CLK:A and CLK:B | pass CLK:A | pass CLK:B |
| CLK:B only | patterns, internal clock | pass CLK:B |
| neither | patterns | patterns |

  CLK:A still sets the tempo or ratio when it is patched. Patching or unplugging a clock ends every gate cleanly.
- **Reset (red):** each CLK:B pulse restarts both groups (all six channels), so the next tick plays step 1. FOUR to SIX follow CLK:A.

## Reset to default settings

Hold STEPS and ROTATE together for 5 seconds. The LEDs blink, go solid for the last second, then every LED flashes. Release early to cancel. Settings save by themselves 3 seconds after your last change.
