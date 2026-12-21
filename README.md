# Infinity Drone

A drone pad pedal for the __Daisy Seed__. Pick a sound and a key with your feet, press Start, and it plays an endless, slowly moving pad underneath the band – the kind of carpet you hear in worship sets between songs, during prayer or under a reading. Changing the key fades smoothly into the new one, so you can follow the set list without anyone noticing.

It fits into a guitar pedal case with an OLED display and five foot switches. No MIDI, no laptop, no samples: every sound is generated live on the Daisy.

![Infinity Drone in a pedal case (design render)](hardware/enclosure/renders/pedal_front.png)

## The sounds

| Name | Character |
|------|-----------|
| `WARM` | Full and soft, the all-rounder. Calibrated against a reference pad recording. |
| `RING` | A ray of sunlight falling through the leaves of a tree: open fifths high up, clear tones that swell and fade like flickering light, with a lot of shimmer on top. |
| `DEEP` | Sunbeams through water: a wide, soft stack of roots and fifths with gentle waves, high tones that sparkle like light under water and now and then a few air bubbles rising from the deep. |
| `WIND` | A cool summer breeze: a high, clear and bright chord with softly sparkling top tones and a bright, shimmering hall. |

None of the pads has a third, so they work under major and minor chords. `RING` has a quiet sixth and ninth in it (sus2/6), `DEEP` a quiet ninth and a soft major seventh, `WIND` a ninth, a major seventh and a fourth high up; they sit most nicely under major chords.

## Controls

There are five foot switches:

| Switch | Function |
|--------|----------|
| 1 | **Start** – fade into the selected sound and key |
| 2 | **Stop** – fade out |
| 3 | **Set** – select the next sound |
| 4 | **Prev** – key one semitone down |
| 5 | **Next** – key one semitone up |

Set, Prev and Next only *prepare* the change – nothing happens to the sound until you press Start. That way you can dial in the next key during a song and switch exactly when you want to.

The display is split in two. The left half shows what is playing right now, the right half what Start will play. While a change is waiting, the right half is inverted, so you can see from a distance that something is prepared. After Stop the left half shows `...` until the sound has faded out.

Keys run from C# to C and are written as on lead sheets (Db, Eb, F#, Ab, Bb).

## What you need

### Daisy Seed
The __Daisy Seed__ is the core of this project. It has a powerful processor for audio and is pretty affordable. Any version works; the sketch doesn't use the extra SDRAM. If you live in North America, you can get it here: https://electro-smith.com/products/daisy-seed. In Europe, try https://www.electrokit.com/en/electrosmith-daisy-seed-embedded-dsp-platform.

### Display
We are using this one: https://www.otronic.nl/en/24-inch-oled-display-128x64-i2c-ssd1309-33v.html. Any 128x64 OLED with I2C and an SSD1306 or SSD1309 controller should work. The code expects the I2C address `0x3C`.

### Other hardware
Five foot switches (momentary), a breadboard or perfboard, some jumper wires and an audio cable. For a first test an audio interface is handy to listen to the Daisy and record it.

### Enclosure
A design for a 145 x 121 x 39.5 mm die-cast box (1590XX size) – 3D model, renders and a 1:1 drilling template – is in [`hardware/enclosure`](hardware/enclosure).

## Wiring

```
                           ______________________________
                          |                              |
                          |  1                        40 |  GND  -> display GND
                          |  2                        39 |
                          |  3                        38 |  3V3  -> display VCC
                          |  4                        37 |
                          |  5                        36 |
                          |  6                        35 |
                          |  7                        34 |
                          |  8                        33 |
                          |  9                        32 |
                          | 10                        31 |
                          | 11                        30 |
display SCL  <- D11       | 12                        29 |
display SDA  <- D12       | 13                        28 |
                          | 14                        27 |
                          | 15                        26 |  D19  SWITCH 5 (Next)  -> GND
                          | 16                        25 |  D18  SWITCH 4 (Prev)  -> GND
                          | 17                        24 |  D17  SWITCH 3 (Set)   -> GND
Interface <- AUDIO OUT 1  | 18                        23 |  D16  SWITCH 2 (Stop)  -> GND
Interface <- AUDIO OUT 2  | 19                        22 |  D15  SWITCH 1 (Start) -> GND
             AUDIO GND    | 20                        21 |
                          |______________________________|
```

The switches need no resistors, the Daisy's internal pull-ups are used.

**One thing to watch out for:** pin 20 is the analog ground for the audio, pin 40 the digital ground. Don't connect the two yourself – the Daisy already does that internally. If you do, you'll hear the display as a quiet hum on the audio output.

## Installing

We are using the Arduino IDE. This video shows how to set it up for the Daisy: https://www.youtube.com/watch?v=UyQWK8JFTps.

You need these versions – newer ones currently break the display:

| What | Version |
|------|---------|
| Board package *STM32 MCU based boards* | 2.12.0 |
| DaisyDuino | latest |
| Adafruit GFX Library | 1.12.6 |
| Adafruit SSD1306 | 2.5.18 |

With Adafruit GFX 2.x the sketch doesn't compile (errors about `BRR`), and with the board package 3.x the display stays dark.

Board settings:
- Board: *Generic STM32H7 Series*, board part number: *Daisy Seed*
- Upload method: *STM32CubeProgrammer (DFU)*

To upload, hold BOOT on the Daisy, press and release RESET, then let go of BOOT. After the upload the Arduino IDE may show the board as disconnected – that's normal, the sketch is running. The LED on the Daisy blinks slowly while everything is fine.

## How the sound is made

There are no samples and no classic synth oscillators. Each sound is built from about 20 sine tones (additive synthesis), and the life in it comes from small things:

- Every tone is really **two sine waves**, slightly detuned against each other and placed left and right. They beat slowly, which makes the pad breathe and gives it its width. There are no filters and no sharp waveforms, so it can't buzz.
- Each tone wanders slowly and randomly in level and pitch, so the pad never repeats itself.
- Behind it sits a large reverb (an 8-line feedback delay network) with an optional shimmer that adds the octave above.
- `WARM` was measured against a reference recording – levels, beating speed, width and attack – and calibrated until it matched. `RING` started from a second reference and was then made thinner and brighter on purpose. `DEEP` and `WIND` were matched to the pads at the start of two worship songs.
- The sounds are written in A. When you change the key, the pad stays roughly at the same height (within −5 to +6 semitones of A) instead of simply moving up or down. Single tones that would rub against each other are moved by an octave, and the volume is matched so that every key sounds equally loud.

## Listening on your computer

The sound engine doesn't depend on the Daisy, so you can render the presets to WAV files on your computer and listen to them before uploading:

```
cd tools
clang++ -std=c++20 -O2 -I.. render.cpp ../Presets.cpp -o render && ./render ../renders
```

Each file plays A, D and E and then stops, so you hear the key changes and the reverb tail. `tools/demos.cpp` renders a few longer examples: every sound on its own, all four side by side, a typical worship set and lots of key changes.

## Files

| File | What's in it |
|------|--------------|
| `InfinityDrone.ino` | Buttons, display and the audio callback |
| `Engine.h` | Three sound slots for smooth crossfades, the reverb, the master output |
| `Pad.h` | One sound: its sine pairs, the random movement, the fade, and the voicing per key |
| `ShimmerReverb.h` | Reverb and shimmer |
| `DSP.h` | Small building blocks: sine oscillator, random wander, delay lines |
| `Presets.cpp` | The four sounds – this is the place to start if you want to make your own |
| `tools/` | Render tools for the computer and a small test sketch for the display |

## Tweaking

To see how much of the processor is in use, set `SHOW_CPU_LOAD` in `InfinityDrone.ino` to 1 and open the serial monitor. A sound uses roughly 40 sine oscillators plus the reverb, and up to three sounds can play at once during a crossfade – so if you build your own presets with many more tones, keep an eye on this.

## License

GNU General Public License v3, see `LICENSE`.
