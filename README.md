# Infinity Drone

A drone pad pedal for the __Daisy Seed__. Pick a sound and a key with your feet, press Start, and it plays an endless, slowly moving pad underneath the band – the kind of carpet you hear in worship sets between songs, during prayer or under a reading. Changing the key fades smoothly into the new one, so you can follow the set list without anyone noticing.

It fits into a guitar pedal case with an OLED display and five foot switches. No MIDI, no laptop, no samples: every sound is generated live on the Daisy.

## The sounds

| Name | Character |
|------|-----------|
| `WARM` | A warm summer meadow: full and soft, the all-rounder. |
| `RING` | A ray of sunlight falling through the leaves of a tree: open fifths high up, clear tones that swell and fade like flickering light, with a lot of shimmer on top. |
| `DEEP` | Sunbeams through water: a wide, soft stack of roots and fifths with gentle waves, high tones that sparkle like light under water and now and then a few air bubbles rising from the deep. |
| `WIND` | A cool summer breeze: a high, clear and bright chord with softly sparkling top tones and a bright, shimmering hall. |

The pads are built on roots and fifths without a third in the body of the sound, so they work under major and minor chords. On top they have a few colours: `WARM` a quiet ninth and, very high up and very soft, the major third that is a natural overtone of the root; `RING` a quiet sixth and ninth (sus2/6); `DEEP` a ninth and a major seventh among its sparkling top tones; `WIND` a ninth, a major seventh and a fourth high up. So they all sit most nicely under major chords.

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

The left half of the display shows the key: its name in the middle of a circle of twelve dots, arranged like the hours of a clock with C at the top. The full dot is the key that is playing. The right half shows the sound as a picture: a sun for `WARM`, rings for `RING`, waves for `DEEP` and gusts for `WIND`. The picture moves while the sound plays.

What you prepare lights up as a bright disc, right in its place: the middle of the circle for a new key, the picture for a new sound. So you can see from a distance that a change is waiting for Start. On the circle a ring marks the prepared key, and the full dot stays on the one that is playing. The bar below the picture grows while a sound fades in and shrinks while it fades out; when it is gone, the pedal is silent.

Keys run from C# to C and are written as on lead sheets (Db, Eb, F#, Ab, Bb).

## What you need

### Daisy Seed
The __Daisy Seed__ is the core of this project. It has a powerful processor for audio and is pretty affordable. Any version works; the sketch doesn't use the extra SDRAM. If you live in North America, you can get it here: https://electro-smith.com/products/daisy-seed. In Europe, try https://www.electrokit.com/en/electrosmith-daisy-seed-embedded-dsp-platform.

### Display
We are using this one: https://www.otronic.nl/en/24-inch-oled-display-128x64-i2c-ssd1309-33v.html. Any 128x64 OLED with I2C and an SSD1306 or SSD1309 controller should work. The code expects the I2C address `0x3C`.

### Other hardware
Five foot switches (momentary), a breadboard or perfboard, some jumper wires and an audio cable. For a first test an audio interface is handy to listen to the Daisy and record it.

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
- USB support: *CDC (generic 'Serial' supersede U(S)ART)* – for the serial monitor and so that a `.bin` for the web programmer matches what the IDE uploads
- Optimize: *Faster (-O2)*

To upload, hold BOOT on the Daisy, press and release RESET, then let go of BOOT. After the upload the Arduino IDE may show the board as disconnected – that's normal, the sketch is running. The LED on the Daisy blinks slowly while everything is fine.

## Updating a finished pedal

Once the sketch is on the Daisy, it can be updated without opening the case – handy if you build pedals for friends:

1. Connect the Daisy's USB port to a computer.
2. Hold **Stop** and **Start** while switching the pedal on. The display shows `UPDATE` and the version that is on it now.
3. Open [flash.daisy.audio](https://flash.daisy.audio) in Chrome or Edge, choose the `.bin` file of the new version (from the [releases](https://github.com/jlsmkr/infinityDrone/releases)) and press *Program*. The Arduino IDE can upload in this mode as well, without BOOT and RESET.
4. Switch the pedal off and on again. The version it now runs is shown for a moment at start-up.

Update mode uses the bootloader built into the Daisy's chip, the same one BOOT and RESET start. It can't be overwritten, so if an update goes wrong, simply do it again. To leave update mode without updating, switch the pedal off and on.

To make the `.bin` file for a release, raise `FIRMWARE_VERSION` in `InfinityDrone.ino`, choose *Sketch → Export Compiled Binary* in the Arduino IDE and then run

```
python3 tools/make_bin.py build/<board>/InfinityDrone.ino.bin InfinityDrone-v1.2.0.bin
```

The web programmer only accepts files built like Electrosmith's own (it checks the first four bytes); the script adjusts these four bytes, which the sketch never uses.

## How the sound is made

There are no samples and no classic synth oscillators. Each sound is built from 8 to 32 tones (additive synthesis), and the life in it comes from small things:

- Every tone is really **two sine waves**, slightly detuned against each other and placed left and right. They beat slowly, which makes the pad breathe and gives it its width. There are no sharp waveforms, so it can't buzz.
- Each tone wanders slowly and randomly in level and pitch, so the pad never repeats itself.
- A few extras give each pad its character: a fine, fast pitch flutter that turns tones into soft bands, quiet bands of breath-like noise high up instead of a tone, top tones that flare up now and then and fade back (sparkle), and in `DEEP` slow waves through the spectrum and the rising air bubbles.
- Behind it sits a large reverb (an 8-line feedback delay network) with an optional shimmer that adds the octave above.
- The pads are inspired by pad sounds from worship recordings, not copied from them. Listening to a few of those helped to understand what makes such a pad work – which tones it uses, how bright and how wide it is, how it moves – and that served as a starting point. No audio was sampled or reused: every sound is built from scratch out of sine tones, and each one was then shaped by ear around its own picture (a summer meadow, sunlight through leaves, sunbeams through water, a summer breeze). So in the end each pad has a sound of its own.
- The sounds are written in A. When you change the key, the pad stays roughly at the same height (within −5 to +6 semitones of A) instead of simply moving up or down. Single tones that would rub against each other are moved by an octave, the volume is matched so that every key sounds about equally loud, and in the keys that sit higher than A (Bb to Eb, in `WIND` also E) the top tones are a little quieter, so they don't get shrill.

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
| `InfinityDrone.ino` | Buttons and the audio callback |
| `Screen.h` | What the display shows |
| `KeyGlyphs.h` | The letters for the keys, drawn for the display |
| `Pictures.h` | The list of pictures that a sound can have |
| `Engine.h` | Three sound slots for smooth crossfades, the reverb, the master output |
| `Pad.h` | One sound: its sine pairs, the random movement, the fade, and the voicing per key |
| `ShimmerReverb.h` | Reverb and shimmer |
| `DSP.h` | Small building blocks: sine oscillator, random wander, delay lines |
| `Presets.cpp` | The four sounds – this is the place to start if you want to make your own |
| `tools/` | Render tools for the computer and a small test sketch for the display |

## Tweaking

The processor load is printed to the serial monitor at 115200 baud (the average and the peak of the last 2 seconds). To turn this off, set `SHOW_CPU_LOAD` in `InfinityDrone.ino` to 0. A sound uses between 10 and about 55 sine oscillators plus the reverb, and up to three sounds can play at once during a crossfade – so if you build your own presets with many more tones, keep an eye on this. On the Daisy the four pads need about 30 % normally and up to about 60 % while crossfading.

## License

GNU General Public License v3, see `LICENSE`.
