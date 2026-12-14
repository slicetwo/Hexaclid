# Hexaclid front panel

12 HP Eurorack panel, 60.452 x 128.422 mm, 43 round holes and 4 mounting slots. All lettering is in **Barlow Condensed** (SIL Open Font License 1.1, https://github.com/google/fonts/tree/main/ofl/barlowcondensed), converted to outlines. The font files are not included here.

**Status:** checked on the computer only. **No panel has been ordered or fitted yet.** Print `hexaclid_panel_barlow_1to1.pdf` at 100 percent and hold it against the module before ordering, and look at the smallest labels in the manufacturer's Gerber viewer.

| Path | What it is |
|---|---|
| `hexaclid_panel_barlow.svg` | Artwork at real size. White text and lines on black, holes are cut-outs |
| `hexaclid_panel_barlow_1to1.pdf` | The same at 1:1 for a paper fit test |
| `preview.jpg` | Preview (holes shown grey) |
| `gerber/` | RS-274X for a PCB-style panel: `hexaclid_panel.GKO` (outline, holes, slots) and `hexaclid_panel.GTO` (top silkscreen). No copper layer |
| `dxf/` | Cut-outs and label artwork for Front Panel Designer style tools. The label file is untested |
| `source/` | Scripts that generate all of the above. They need the Barlow Condensed TTF files; edit the font paths at the top of `make_panel_v4.py` |

Checks on the Gerbers (read back from the files): 47 enclosed cut-outs in the outline layer, silkscreen clear of every hole, silkscreen overlap with the SVG IoU 0.84. Line and text sizes are meant for a 1.6 mm FR-4 panel with a 0.15 mm minimum line and 1 mm minimum text height.

Generate again: `python3 source/make_panel_v4.py --words --boxed --barlow`, then `python3 source/gerber.py <json> gerber/`.

Licence: CC BY-SA 4.0 for the artwork. Barlow Condensed is under the SIL Open Font License 1.1.
