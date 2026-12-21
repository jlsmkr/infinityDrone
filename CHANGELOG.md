# Changelog

## Unreleased

### Sound
- `AIR` has its own character now – a cool breeze at sunset instead of `WARM` without the bass: an open chain of fifths high up, clear tones without chorus that swell and fade like gusts of wind, a soft brightness that sweeps through now and then, and a longer (28 s), much wetter hall.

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
