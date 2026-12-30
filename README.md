# Hexaclid

![Hexaclid panel guide](docs/panel_guide.png)

A six-channel Euclidean trigger and gate sequencer for Eurorack: replacement firmware and a new 12 HP front panel for a Marbles-style module (STM32F405).

Hexaclid is **not affiliated with or endorsed by Mutable Instruments**. The firmware is a modified version of the open-source Marbles firmware (MIT licence, copyright Emilie Gillet and contributors), and the original copyright notices are kept in every file. Big thanks to Emilie Gillet for making such wonderful and accessible gear.

## What it does

- Six channels (ONE to SIX), 1 to 16 steps each, up to 16 hits (more hits than steps gives ratchets), with Euclidean fill, rotation, gate length, random gate length and gate probability per channel.
- Random gate length reaches up to 99 percent of the gap to the next hit, so sparse patterns can sound tied.
- A FILL CV input for every channel (+-5 V), with a depth setting.
- Two clocks: CLK:A drives ONE to THREE (all six in some modes), CLK:B drives FOUR to SIX. Each has its own ratio (/16 to X4), plus an internal clock of 30 to 300 BPM with tap tempo. The CLOCK jack outputs the master clock.
- Three clock modes, set with the MODE button: Independent, Passthrough (incoming clocks reach the outputs by chance, fill divided by steps, keeping their timing and gate lengths) and Reset (each CLK:B pulse restarts both groups).
- Output shift across the six outputs (SHIFT knob, with CV on the SHIFT jack): moves every pattern one jack along ONE to SIX and back to ONE.
- Swing per channel: hold TAP and turn a channel knob.
- Hold a button and turn a knob to edit, with pickup (knobs never jump) and LED feedback: the TAP LED for pickup, the MODE LED for the fade, and STEPS and ROTATE blips as a hits knob crosses each value.
- Settings save by themselves; hold STEPS and ROTATE for 5 seconds to reset to default settings.

The control guide is in `docs/panel_guide.md`.

## Status

Version 0.2.3. The firmware was developed in small stages, each tested on a PC first and then flashed and tested on hardware. This release is firmware stage 30. The panel has been checked on the computer only: **no panel has been ordered or fitted yet**.

Inside the source the clock groups are still called T and X (from the original code). On the panel and in the guide they are A and B.

## Layout

| Folder | What is in it |
| --- | --- |
| `firmware/` | Files added to or changed in the upstream `pichenettes/eurorack` tree, with build instructions |
| `panel/` | Front panel artwork (Barlow Condensed lettering): Gerber for JLCPCB, DXF, SVG, 1:1 PDF, preview, and the scripts that generate them |
| `docs/` | Guides |

## Safety

- Keep a copy of the stock firmware so you can always go back.
- Never touch the calibration sector (flash 0x08004000).
- Do not flash a build whose tests and build output you have not checked.
- You use this at your own risk.

## Licences

- Firmware, tests, tools: MIT, see `LICENSE`.
- Panel artwork (`panel/`) and docs: CC BY-SA 4.0 (https://creativecommons.org/licenses/by-sa/4.0/), the same family as Mutable Instruments' hardware files.
- Panel lettering: Barlow Condensed, SIL Open Font License 1.1, converted to outlines. The font files are not included in this repository.
- The PCB design of the host module (a Marbles clone) is not part of this repository.
