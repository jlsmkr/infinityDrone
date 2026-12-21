# Infinity Drone

An atmospheric, high-fidelity drone synth for the __Daisy Seed__. It layers several sounds to create infinite drones that appear to move and evolve over time. It is designed to fit into a guitar pedal case with an OLED display and five foot switches.

## Getting Started
### 1. Daisy Seed
The __Daisy Seed__ is the core of this project. It has a powerful digital sound processor (DSP) and is pretty affordable. For this project, we're using the version with 65 MB SSDRAM. If you're living in North America, you can get it here: https://electro-smith.com/products/daisy-seed, if you're in Europe, you can get it here: https://www.electrokit.com/en/electrosmith-daisy-seed-embedded-dsp-platform. Make sure you choose the right version (the one with the extra chip).

We are using the Arduino IDE for programming. To get it running, you can follow this tutorial: https://www.youtube.com/watch?v=UyQWK8JFTps.

### 2. Display
We are using this display: https://www.otronic.nl/en/24-inch-oled-display-128x64-i2c-ssd1309-33v.html. But you can use whatever display you like most. Just make sure it supports I2C and has a resolution of 128x64.

### 3. Other hardware
We are using a breadboard to connect all components. In addition to the Daisy and the display, you will also need five switches, some jumper wires and an audio cable. We recommend using an audiio interface to capture the sound of the Daisy.

## Pinout
```
                           ______________________________
                          |                              |
                          |  1                        40 |  GND
                          |  2                        39 |
                          |  3                        38 |
                          |  4                        37 |
                          |  5                        36 |
                          |  6                        35 |
                          |  7                        34 |
                          |  8                        33 |
                          |  9                        32 |
                          | 10                        31 |
                          | 11                        30 |
                          | 12                        29 |
                          | 13                        28 |
                          | 14                        27 |
                          | 15                        26 |  SWITCH 5 -> GND
                          | 16                        25 |  SWITCH 4 -> GND
                          | 17                        24 |  SWITCH 3 -> GND
Interface <- AUDIO OUT 1  | 18                        23 |  SWITCH 2 -> GND
Interface <- AUDIO OUT 2  | 19                        22 |  SWITCH 1 -> GND
                     GND  | 20                        21 |
                          |______________________________|
```

## Sound engine
The pad is built with **additive synthesis**, modelled on a reference worship pad in A. A frequency
analysis of that recording showed that it is made of about 20 clean partials: root, fifth, octave
and ninth across four octaves plus a few soft overtones. Its life comes from partials that beat
slowly against themselves (0.2-0.9 Hz, deep in the bass, shallow at the top). So:

- Each partial is a **pair of sine oscillators**, detuned by its beating rate and placed on opposite
  sides of the stereo field. There are no filters and no harsh waveforms, so it can't buzz or hiss.
- Levels, beating rates and depths, stereo width and attack of `WARM` were measured from the
  reference and calibrated against it. `AIR` started from a second reference and was then made
  thinner and brighter on purpose. `DEEP` and `HALO` are derived from `WARM`.
- A slow random level and pitch wander per partial keeps it from ever repeating.
- The presets are written in A. Every key is played within -5 .. +6 semitones of A, so the pad
  stays near the register of A; single tones that would clash are moved an octave, and the
  level is matched to A (`ComputeVoicing` in `Pad.h`).
- A dark 8-line FDN hall with an optional octave-up shimmer sits behind it.

Controls (5 foot switches):
- **Start** – crossfade into the prepared pad and key
- **Stop** – fade out
- **Set** – prepare the next pad
- **Prev / Next** – prepare the key (C#/Db up to C, flats as on lead sheets)

Display: left is what is playing, right what Start will play. The right half is inverted
while a change is prepared. After Stop the left half shows "..." until the pad has faded out.

Files:
- `DSP.h` – building blocks (sine table oscillator, random wander, delay lines, fades)
- `Pad.h` – one pad: the partial pairs, wander and fade
- `ShimmerReverb.h` – the hall and shimmer; its ~370 KB of buffers live in SDRAM
- `Engine.h` – 3 pad slots for long crossfades between keys, reverb, master
- `Presets.cpp` – the sounds. Voicings have no third, so a pad fits every chord in its key.

CPU: roughly 40 sine oscillators per sounding pad plus the reverb. Set `SHOW_CPU_LOAD` in
`InfinityDrone.ino` to 1 to print the measured load to the serial monitor.

### Listening on your computer
The engine has no Daisy dependencies, so you can render the presets to WAV files:
```
cd tools
clang++ -std=c++20 -O2 -I.. render.cpp ../Presets.cpp -o render && ./render ../renders
```
Each file plays A, D and E and then stops, so you hear the crossfades and the reverb tail.
