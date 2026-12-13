# Hexaclid

A six-channel Euclidean trigger and gate sequencer for Eurorack, built as replacement firmware and a new front panel for a Marbles-style module (STM32F405).

Hexaclid is **not affiliated with or endorsed by Mutable Instruments**. The firmware is a modified version of the open-source Marbles firmware (MIT licence, Emilie Gillet), and the original copyright notices are kept in every file.

## What it does

- Six channels, 1 to 16 steps each, with Euclidean hits, rotation, gate length, random gate length, and gate probability per channel.
- Random gate length reaches up to 99 percent of the gap to the next hit, so sparse patterns can sound tied.
- Fill CV input on every channel, with a per-channel depth setting.
- Two clock groups (One to Three on TCLK, Four to Six on XCLK), each with its own ratio (/16 to x4), internal clock 30 to 300 BPM, tap tempo.
- Three X clock modes: Independent, Pass (probability pass-through), Reset.
- Output shuffle across the six outputs, with CV.
- Hold-a-button-and-turn editing with pickup (knobs never jump) and LED feedback.
- Settings save automatically; hold STEPS and ROTATE for 5 seconds to reset to stock values.

## Status

Developed in small stages, each tested on a PC first, then flashed and tested on hardware. The current firmware is stage 18. See `firmware/` for how the files fit onto the upstream tree.

## Layout

| Folder | What is in it |
| --- | --- |
| `firmware/` | Files that are added to or changed in the upstream `pichenettes/eurorack` tree (`marbles/marbles.cc`, `marbles/ui.cc`, `marbles/ui.h`, `marbles/makefile`, `marbles/euclid/`, `build_notes/`) |
| `docs/` | Guides |

## Safety

- Keep a copy of the stock firmware so you can always go back.
- Never touch the calibration sector (flash 0x08004000).
- Do not flash a build whose tests and build output you have not checked.
- You use this at your own risk.

## Licences

- Firmware, tests, tools: MIT, see `LICENSE`.
- The PCB design of the host module (a Marbles clone) is not part of this repository.
