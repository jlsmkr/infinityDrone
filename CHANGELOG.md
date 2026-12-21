# Changelog

## v1.1.0 – 2026-12-21

All four pads were reworked, each inspired by its own moment in nature: `WARM` a warm summer meadow, `RING` a ray of sunlight falling through the leaves of a tree, `DEEP` sunbeams through water and `WIND` a cool summer breeze. Crossfades between big pads no longer overload the Daisy, and two pads have new names.

### Sound
- `WARM` is steadier and no longer wobbles: much less pitch drift, shallower and slower beating in the bass, and a calmer reverb modulation.
- `WARM` sounds much closer to the reference pad and less like an organ: every tone is now a small ensemble of slightly detuned voices instead of one pure sine, and the balance of all tones was matched to the reference, so the mids and highs are fuller and the bass no longer dominates.
- `WARM` is breathier, softer at the top and wider: a fast, fine pitch flutter smears every tone into a soft band like in the reference, a quiet breath under the upper tones (shaped like the reference's, so it adds air without hiss) takes away the organ-like purity, the bass is spread wider and the reverb has a little more shimmer.
- `WARM` shimmers: its high overtones flare up now and then and fade back like in the reference, and the mids are a little less present.
- `RING` (formerly `AIR`) has its own character now – a ray of sunlight falling through the leaves of a tree instead of `WARM` without the bass: an open chain of fifths high up, clear tones without chorus that swell and fade like light flickering through leaves, a soft brightness that sweeps through now and then, and a longer (28 s), much wetter hall.
- `DEEP` is no longer a muffled underwater organ but sunbeams through water: a wide, soft stack of roots and fifths over four octaves modelled on the pad at the start of a well-known worship song, with gentle waves rolling through the mids, high tones that sparkle like light under water and, now and then, a few big air bubbles that rise from the deep, each one a little higher.
- `WIND` (formerly `HALO`) is no longer a choir "aah" but a cool summer breeze: a high, clear, bright chord modelled on the pad at the start of another well-known worship song – root and fifth with the ninth, major seventh and fourth as bright colours, almost pure tones with very little bass, softly sparkling top tones, a bright shimmering hall and a wide stereo image.
- `WIND` in E is no longer almost an octave below D: E now sits just above D and Eb, so this high, bright pad stays bright (the lowest key is now F). New optional preset setting `voicing_offset` for this.

### Changed
- Two pads have new names: `AIR` is now `RING` and `HALO` is now `WIND`.

### Fixed
- Crossfades between big pads overloaded the Daisy (crackling, hissing, a sluggish display). Now the pads' state and the sine table live in the fast DTCM memory and the reverb's delay lines in the internal RAM instead of the slow external SDRAM; the sine table is bigger, so it needs no interpolation; each voice is computed for a short run of samples at a time; and the core runs at 480 instead of 400 MHz. The sound is unchanged.
- With `SHOW_CPU_LOAD` the audio CPU load is now also shown small in the corner of the display.

### Engine
- New optional preset settings: `stereo_width` (sides louder than the middle; a mono sum stays the same) and `bubble_rate`/`bubble_db` (rising air bubbles in the key). Presets that don't use them sound exactly as before.
- The core now runs at 480 MHz (instead of the 400 MHz the Arduino board package sets for the Daisy Seed).

### Requirements
- Any Daisy Seed works now: the reverb no longer needs the extra 65 MB SDRAM.
- Libraries and board package as for v1.0.0.

## v1.0.0 – 2026-12-21

The first real release. The pedal now plays four finished pads in every key, with smooth key changes and a display that shows what is playing and what comes next.

### Sound
- New sound engine built from scratch: every pad is made of slowly beating sine pairs instead of filtered oscillators, so it can't buzz or hiss and never repeats itself.
- Large hall reverb with an optional octave-up shimmer. Its buffers live in the Daisy's SDRAM.
- Four pads:
  - `WARM` – full and soft, calibrated against a reference worship pad and then tuned by ear (less rubbing, wider, more reverb).
  - `AIR` – thin, bright and airy with a lot of shimmer.
  - `DEEP` – dark and muffled, like a drone heard under water.
  - `HALO` – a choir-like "aah".
- The pads stay at roughly the same height in every key instead of moving up and down with it. Tones that would rub against each other are moved by an octave, and every key is equally loud.
- Key changes crossfade smoothly, and Stop fades out with a long reverb tail.

### Controls and display
- Five foot switches: Start, Stop, Set (next sound), Prev and Next (key down / up).
- Set, Prev and Next only prepare the change – Start plays it. That way the next key can be dialled in during a song.
- The display shows the playing sound and key on the left and the prepared one on the right. The right half is inverted while a change is waiting.

### Fixes
- The pedal no longer freezes when the switches are pressed quickly one after another.
- No more noise when switching to another key.
- `AIR` no longer wobbles or rubs in some keys.

### Other
- Render tools to listen to the pads on a computer (`tools/render.cpp`, `tools/demos.cpp`) and a small test sketch for the display (`tools/DisplayTest`).
- README with wiring, setup, known library pitfalls and an explanation of how the sound is made.

### Requirements
- Daisy Seed with 65 MB SDRAM, 128x64 I2C OLED (SSD1306 or SSD1309), five momentary foot switches.
- Arduino IDE with STM32 board package 2.12.0, DaisyDuino, Adafruit GFX 1.12.6 and Adafruit SSD1306 2.5.18. Newer versions of the board package and of Adafruit GFX currently break the display.

## Before v1.0.0

Early prototypes, without a release:
- A first proof of concept that controlled a pad with two buttons.
- Five working foot switches and a first pad prototype.
- Display support and pad names.
