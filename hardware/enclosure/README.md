# Enclosure

A design for building the pedal into a 145 x 121 x 39.5 mm die-cast aluminium box (Hammond 1590XX size): five foot switches in the four corners and at the bottom centre, the display in the middle, a volume knob at the top and the connectors on the back.

![Front](renders/pedal_front.png)

| Top | Back |
|-----|------|
| ![Top](renders/pedal_top.png) | ![Back](renders/pedal_back.png) |

## Files

| File | What it is |
|------|------------|
| `drilling_template.pdf` / `.svg` | 1:1 drilling template (A4) for the top face and the back wall, with every hole measured from the edges. Print at 100 % and check the 50 mm bar. |
| `pedal.usdz` | 3D model; on a Mac select it in the Finder and press the space bar to turn it around. |
| `pedal.glb` | The same 3D model for other viewers (e.g. a browser glTF viewer). |
| `pedal.blend` | The Blender scene with lights and cameras. |
| `renders/` | The three pictures above. |
| `layout.py` | All positions and sizes in one place. Change them here and rebuild. |
| `model.py`, `display_texture.py`, `template.py` | Scripts that build everything from `layout.py`. |

## Layout

| Part | Where | Hole |
|------|-------|------|
| Foot switches STOP, START | top left, top right | Ø 12.2 mm |
| Foot switches KEY DOWN, PRESET, KEY UP | bottom left, bottom centre, bottom right | Ø 12.2 mm |
| Display (2.42" SSD1309) | centre, 8.5 mm above the middle | window 58 x 31 mm |
| Volume pot | top centre | Ø 7.5 mm |
| OUT L, OUT R (6.35 mm jacks) | back | Ø 9.6 mm |
| Daisy USB (for updates) | back | slot 12 x 7 mm |
| 9 V DC (2.1 mm barrel jack) | back | Ø 12.2 mm |

The labels and the switches in the code (see the wiring in the main README): STOP = Stop (D16), START = Start (D15), KEY DOWN = Prev (D18), PRESET = Set, the next sound (D17), KEY UP = Next (D19).

## Before drilling

- The sizes of the display module, the jacks and the switches are typical values. Measure your parts and adjust `layout.py`. The display needs the most care: the window must sit over the visible area of your module.
- Inside, the jacks on the back and the pot are close to each other. Hold the parts in the box before drilling.
- The USB slot must line up with the Daisy's USB port, so mount the Daisy (on its perfboard) against the back wall at that height.

## Wiring notes for the new parts

- **Volume:** a dual-gang log pot (e.g. A10k) between the Daisy's audio outputs and the jacks, one gang per channel: Daisy output to the top end, jack to the wiper, the bottom end to audio ground (pin 20). The sketch doesn't need to know about it.
- **Power:** a 9 V pedal power supply (centre negative) to the Daisy's VIN (pin 39) and ground. The Daisy Seed takes a wide input range on VIN (check the current datasheet). Add a diode against reverse polarity.

## Rebuilding

The model and the renders need [Blender](https://www.blender.org) (tested with 4.3), the template needs Python with matplotlib and Pillow:

```bash
cd hardware/enclosure
python display_texture.py /tmp/display.png
blender -b -P model.py -- . /tmp/display.png
mv pedal_*.png renders/
python template.py .
```
