#include "Presets.h"

// Each pad is a list of partials: {note, harmonic, level dB, beat Hz, depth, width}
//   note      semitones relative to the selected key (key = A -> 0 is A4, -24 is A2)
//   harmonic  1 = the note itself, 3 / 5 = a soft overtone of that note
//   level dB  relative to the loudest partial
//   beat Hz   how fast the partial's two oscillators beat against each other
//   depth     0..1, how deep that beating is
//   width     0..1, how far apart in stereo the two oscillators sit
//
// Voicings use root, fifth, octave and ninth but no third, so a pad fits
// every chord in its key.
//
// The four pads are deliberately different instruments:
//   WARM  a warm summer meadow: classic warm pad (modelled on a reference recording)
//   RING  sunlight through the leaves of a tree: open fifths high up, tones that come and go
//   DEEP  sunbeams through water: wide roots and fifths, waves, sparkle, air bubbles
//   WIND  a cool summer breeze: a high, clear, bright chord with softly sparkling top tones

const PadPreset PRESETS[] = {
  // Modelled on the reference worship pad in A. Each tone is a small
  // ensemble of slightly detuned voices (like in the reference) instead of
  // one pure sine, which sounded like an organ pipe. The level of every tone
  // was matched to the reference, the C#6 overtone included. A fast, fine
  // pitch flutter on every oscillator smears each tone into a soft band as
  // wide as in the reference. Above about 1 kHz the reference is not purely
  // tonal: a soft breath lies under the tones and falls off steeply towards
  // the top. Six wide, twice-filtered breath bands on the chord tones copy
  // that shape (matched to the reference within a few dB up to 10 kHz), so
  // there is air but no hiss. The high overtones (B6, C#7, E7, A7) are not
  // steady: like in the reference they flare up now and then and fade back,
  // which gives the subtle shimmer. Kept steady on purpose otherwise: little
  // slow drift, shallow slow beating in the bass and a calm reverb, so the
  // pad does not wobble.
  {
    .name = "WARM",
    .partials = {
      {-24, 1,   -2.1f, 0.35f, 0.35f, 1.00f,   0.0f, 0.0f},  // A2
      {-17, 1,   -3.5f, 0.21f, 0.30f, 1.00f,   0.0f, 0.0f},  // E3
      {-12, 1,  -11.9f, 0.45f, 0.32f, 1.00f,   0.0f, 0.0f},  // A3
      { -5, 1,  -13.7f, 0.23f, 0.25f, 1.00f,  -4.8f, 0.0f},  // E4 (low)
      { -5, 1,  -13.7f, 0.31f, 0.25f, 1.00f,   4.8f, 0.0f},  // E4 (high)
      {  0, 1,  -17.6f, 0.27f, 0.25f, 1.00f,  -4.8f, 0.0f},  // A4 (low)
      {  0, 1,  -17.6f, 0.37f, 0.25f, 1.00f,   4.8f, 0.0f},  // A4 (high)
      {  2, 1,  -21.7f, 0.40f, 0.08f, 0.95f,   0.0f, 0.0f},  // B4
      {  7, 1,  -20.7f, 0.21f, 0.25f, 1.00f,  -8.0f, 0.0f},  // E5 (low)
      {  7, 1,  -20.7f, 0.27f, 0.25f, 1.00f,   0.0f, 0.0f},  // E5 (mid)
      {  7, 1,  -20.7f, 0.33f, 0.25f, 1.00f,   8.0f, 0.0f},  // E5 (high)
      { 12, 1,  -19.1f, 0.19f, 0.25f, 1.00f,  -8.0f, 0.0f},  // A5 (low)
      { 12, 1,  -19.1f, 0.29f, 0.25f, 1.00f,   0.0f, 0.0f},  // A5 (mid)
      { 12, 1,  -19.1f, 0.36f, 0.25f, 1.00f,   8.0f, 0.0f},  // A5 (high)
      { 14, 1,  -22.3f, 0.23f, 0.25f, 1.00f,  -4.8f, 0.0f},  // B5 (low)
      { 14, 1,  -22.3f, 0.31f, 0.25f, 1.00f,   4.8f, 0.0f},  // B5 (high)
      { 19, 1,  -22.7f, 0.22f, 0.25f, 1.00f,  -8.0f, 0.0f},  // E6 (low)
      { 19, 1,  -22.7f, 0.28f, 0.25f, 1.00f,   0.0f, 0.0f},  // E6 (mid)
      { 19, 1,  -22.7f, 0.35f, 0.25f, 1.00f,   8.0f, 0.0f},  // E6 (high)
      { 24, 1,  -22.7f, 0.24f, 0.25f, 1.00f,  -4.8f, 0.0f},  // A6 (low)
      { 24, 1,  -22.7f, 0.33f, 0.25f, 1.00f,   4.8f, 0.0f},  // A6 (high)
      {-12, 5,  -31.4f, 0.30f, 0.05f, 1.00f,   0.0f, 0.0f},  // C#6 (5th harmonic of A3)
      {  7, 3,  -24.5f, 0.30f, 0.05f, 1.00f,   0.0f, 0.0f, 18.0f},  // B6  (3rd harmonic of E5), sparkles
      { 12, 3,  -16.5f, 0.30f, 0.05f, 1.00f,   0.0f, 0.0f, 18.0f},  // E7  (3rd harmonic of A5), sparkles
      { 12, 4,  -25.5f, 0.30f, 0.05f, 1.00f,   0.0f, 0.0f, 18.0f},  // A7  (4th harmonic of A5), sparkles
      {  0, 1,  -34.6f, 0.00f, 0.00f, 1.00f,   0.0f, 200.0f},  // A4 breath
      {  7, 1,  -41.3f, 0.00f, 0.00f, 1.00f,   0.0f, 200.0f},  // E5 breath
      { 12, 1,  -23.9f, 0.00f, 0.00f, 1.00f,   0.0f, 250.0f},  // A5 breath
      { 19, 1,  -29.5f, 0.00f, 0.00f, 1.00f,   0.0f, 300.0f},  // E6 breath
      { 24, 1,  -26.8f, 0.00f, 0.00f, 1.00f,   0.0f, 350.0f},  // A6 breath
      { 31, 1,  -33.0f, 0.00f, 0.00f, 1.00f,   0.0f, 450.0f},  // E7 breath
      {  0, 5,  -23.5f, 0.30f, 0.05f, 1.00f,   0.0f, 0.0f, 18.0f},  // C#7 (5th harmonic of A4), sparkles
    },
    .partial_count = 32,
    .wander_db = 1.0f,
    .wander_rate = 0.06f,
    .drift_cents = 1.0f,
    .attack = 7.0f,
    .release = 5.0f,
    .reverb_time = 20.0f,
    .reverb_mix = 0.75f,
    .shimmer = 0.25f,
    .reverb_mod_depth = 50.0f,
    .reverb_mod_rate = 0.40f,
    .jitter_cents = 35.0f,
    .jitter_rate = 14.0f,
    .smooth_breath = true,
  },
  // A ray of sunlight falling through the leaves of a tree. Not WARM without
  // the bass, but its own shape: a chain of open fifths (A E B F#) high up,
  // with no thick octave stacks and no ensemble chorus, so it sounds clear
  // and cool. The tones swell and fade on their own like light flickering
  // through leaves, and a soft brightness sweeps through the upper range
  // now and then. The top is made of very narrow
  // breathing noise bands; a long, very wet hall with octave shimmer.
  {
    .name = "RING",
    .partials = {
      { -12, 1,  -23.0f, 0.22f, 0.25f, 1.00f, 0.0f, 0.0f},  // A3  root, quiet
      {  -5, 1,  -17.0f, 0.27f, 0.25f, 1.00f, 0.0f, 0.0f},  // E4  fifth
      {   2, 1,  -15.0f, 0.31f, 0.25f, 1.00f, 0.0f, 0.0f},  // B4  ninth
      {   9, 1,  -23.0f, 0.36f, 0.25f, 1.00f, 0.0f, 0.0f},  // F#5 sixth
      {  12, 1,  -15.0f, 0.33f, 0.25f, 1.00f, 0.0f, 0.0f},  // A5  octave
      {  19, 1,  -19.0f, 0.40f, 0.40f, 1.00f, 0.0f, 5.0f},  // E6  (breath)
      {  26, 1,  -25.0f, 0.45f, 0.40f, 1.00f, 0.0f, 5.0f},  // B6  (breath)
      {  31, 1,  -29.0f, 0.50f, 0.40f, 1.00f, 0.0f, 5.0f},  // E7  (breath)
    },
    .partial_count = 8,
    .wander_db = 7.0f,
    .wander_rate = 0.09f,
    .drift_cents = 5.0f,
    .attack = 5.5f,
    .release = 6.5f,
    .reverb_time = 28.0f,
    .reverb_mix = 0.85f,
    .shimmer = 0.45f,
    .sweep_db = 8.0f,
    .sweep_low = 600.0f,
    .sweep_high = 3500.0f,
    .sweep_rate = 0.08f,
    .reverb_damp = 5500.0f,
    .reverb_mod_depth = 60.0f,
    .close_voicing = true,
  },
  // Sunbeams through water. An open stack of roots and fifths over four
  // octaves (A1 .. E5), like the pad at the start of a well-known worship song,
  // with a little more weight in the two lowest roots: no third, only a quiet ninth (B3) and the soft 3rd
  // and 5th harmonics of the low tones (B4, G#5, B5). Every main tone is a small
  // detuned ensemble with fine pitch flutter, so it sounds soft and smeared;
  // the mids reach up to about 1 kHz, a little breath above. Underwater
  // movement: gentle waves roll through the mids and the pitch sways slightly.
  // Light: the high tones flare up now and then like sun spots under water,
  // up to E7. And now and then a few big air bubbles rise from the deep, each
  // one a little higher. Very wide (the sides louder than the middle).
  {
    .name = "DEEP",
    .partials = {
      {-36, 1,  -10.9f, 0.08f, 0.15f, 0.60f,   0.0f, 0.0f},  // A1
      {-24, 1,   -3.6f, 0.22f, 0.25f, 1.00f,  -6.0f, 0.0f},  // A2 (1/2)
      {-24, 1,   -3.6f, 0.28f, 0.25f, 1.00f,   6.0f, 0.0f},  // A2 (2/2)
      {-17, 1,  -12.3f, 0.24f, 0.25f, 1.00f, -15.0f, 0.0f},  // E3 (1/3)
      {-17, 1,  -12.3f, 0.31f, 0.25f, 1.00f,   0.0f, 0.0f},  // E3 (2/3)
      {-17, 1,  -12.3f, 0.20f, 0.25f, 1.00f,  15.0f, 0.0f},  // E3 (3/3)
      {-12, 1,  -15.7f, 0.28f, 0.25f, 1.00f, -10.0f, 0.0f},  // A3 (1/3)
      {-12, 1,  -15.7f, 0.35f, 0.25f, 1.00f,   0.0f, 0.0f},  // A3 (2/3)
      {-12, 1,  -15.7f, 0.24f, 0.25f, 1.00f,  10.0f, 0.0f},  // A3 (3/3)
      {-10, 1,  -28.8f, 0.31f, 0.25f, 1.00f,   0.0f, 0.0f},  // B3
      { -5, 1,  -21.2f, 0.20f, 0.25f, 1.00f, -10.0f, 0.0f},  // E4 (1/3)
      { -5, 1,  -21.2f, 0.28f, 0.25f, 1.00f,   0.0f, 0.0f},  // E4 (2/3)
      { -5, 1,  -21.2f, 0.35f, 0.25f, 1.00f,  10.0f, 0.0f},  // E4 (3/3)
      {  0, 1,  -16.8f, 0.24f, 0.25f, 1.00f,  -6.0f, 0.0f},  // A4 (1/3)
      {  0, 1,  -16.8f, 0.31f, 0.25f, 1.00f,   0.0f, 0.0f},  // A4 (2/3)
      {  0, 1,  -16.8f, 0.20f, 0.25f, 1.00f,   6.0f, 0.0f},  // A4 (3/3)
      {  7, 1,  -15.3f, 0.28f, 0.25f, 1.00f,  -6.0f, 0.0f},  // E5 (1/3)
      {  7, 1,  -15.3f, 0.35f, 0.25f, 1.00f,   0.0f, 0.0f},  // E5 (2/3)
      {  7, 1,  -15.3f, 0.24f, 0.25f, 1.00f,   6.0f, 0.0f},  // E5 (3/3)
      {-17, 3,  -16.1f, 0.31f, 0.10f, 1.00f,   0.0f, 0.0f, 18.0f},  // E3 h3
      {-17, 5,  -14.7f, 0.20f, 0.10f, 1.00f,   0.0f, 0.0f, 18.0f},  // E3 h5
      { 12, 1,  -17.9f, 0.28f, 0.25f, 1.00f,   0.0f, 0.0f, 18.0f},  // A5
      { -5, 3,  -16.1f, 0.35f, 0.10f, 1.00f,   0.0f, 0.0f, 18.0f},  // E4 h3
      { 19, 1,  -34.2f, 0.24f, 0.25f, 1.00f,   0.0f, 0.0f, 18.0f},  // E6
      { 24, 1,  -19.4f, 0.31f, 0.10f, 1.00f,   0.0f, 0.0f, 18.0f},  // A6
      { 26, 1,  -22.4f, 0.20f, 0.10f, 1.00f,   0.0f, 0.0f, 18.0f},  // B6
      { 31, 1,  -23.4f, 0.28f, 0.10f, 1.00f,   0.0f, 0.0f, 18.0f},  // E7
      { 12, 1,  -46.0f, 0.00f, 0.00f, 1.00f,   0.0f, 250.0f},  // A5 breath
      { 19, 1,  -46.0f, 0.00f, 0.00f, 1.00f,   0.0f, 300.0f},  // E6 breath
      { 24, 1,  -36.0f, 0.00f, 0.00f, 1.00f,   0.0f, 350.0f},  // A6 breath
      { 31, 1,  -40.0f, 0.00f, 0.00f, 1.00f,   0.0f, 450.0f},  // E7 breath
    },
    .partial_count = 31,
    .wander_db = 1.5f,
    .wander_rate = 0.06f,
    .drift_cents = 1.5f,
    .attack = 6.0f,
    .release = 6.0f,
    .reverb_time = 16.0f,
    .reverb_mix = 0.70f,
    .shimmer = 0.10f,
    .sweep_db = 6.0f,
    .sweep_low = 250.0f,
    .sweep_high = 1400.0f,
    .sweep_rate = 0.07f,
    .warble_cents = 4.0f,
    .warble_rate = 0.11f,
    .reverb_damp = 3000.0f,
    .reverb_mod_depth = 80.0f,
    .reverb_mod_rate = 0.45f,
    .close_voicing = true,
    .jitter_cents = 30.0f,
    .jitter_rate = 14.0f,
    .smooth_breath = true,
    .stereo_width = 1.50f,
    .bubble_rate = 4.0f,
    .bubble_db = 0.0f,
  },
  // A cool summer breeze: a high, clear, bright chord like the pad at the
  // start of another well-known worship song. Root and fifth (E4 .. A6) with the ninth (B5, B6),
  // the major seventh (G#6) and the fourth (D7) as bright colours, no third.
  // Almost pure tones (just a touch of ensemble low down), very little bass, a
  // little breath on top. The high tones flare up softly now and then, the
  // hall is bright with octave shimmer, and the sides are louder than the middle.
  {
    .name = "WIND",
    .partials = {
      { -5, 1,  -23.0f, 0.16f, 0.25f, 1.00f,  -8.0f, 0.0f},  // E4 (1/2)
      { -5, 1,  -23.0f, 0.22f, 0.25f, 1.00f,   8.0f, 0.0f},  // E4 (2/2)
      {  0, 1,  -17.1f, 0.28f, 0.25f, 1.00f,  -3.0f, 0.0f},  // A4 (1/2)
      {  0, 1,  -17.1f, 0.19f, 0.25f, 1.00f,   3.0f, 0.0f},  // A4 (2/2)
      {  7, 1,  -22.0f, 0.31f, 0.25f, 1.00f,  -3.0f, 0.0f},  // E5 (1/2)
      {  7, 1,  -22.0f, 0.20f, 0.25f, 1.00f,   3.0f, 0.0f},  // E5 (2/2)
      { 12, 1,  -25.5f, 0.28f, 0.25f, 1.00f,   0.0f, 0.0f},  // A5
      { 14, 1,  -24.0f, 0.35f, 0.25f, 1.00f,   0.0f, 0.0f},  // B5
      { 19, 1,  -10.4f, 0.24f, 0.25f, 1.00f,   0.0f, 0.0f, 12.0f},  // E6
      { 23, 1,  -11.9f, 0.31f, 0.25f, 1.00f,   0.0f, 0.0f, 12.0f},  // G#6
      { 24, 1,  -21.4f, 0.20f, 0.25f, 1.00f,   0.0f, 0.0f, 12.0f},  // A6
      { 26, 1,  -16.5f, 0.28f, 0.25f, 1.00f,   0.0f, 0.0f, 12.0f},  // B6
      { 29, 1,  -20.9f, 0.35f, 0.25f, 1.00f,   0.0f, 0.0f, 12.0f},  // D7
      { 31, 1,  -30.4f, 0.00f, 0.00f, 1.00f,   0.0f, 350.0f},  // E7 breath
      { 36, 1,  -33.4f, 0.00f, 0.00f, 1.00f,   0.0f, 450.0f},  // A7 breath
    },
    .partial_count = 15,
    .wander_db = 1.5f,
    .wander_rate = 0.08f,
    .drift_cents = 1.5f,
    .attack = 5.0f,
    .release = 6.0f,
    .reverb_time = 18.0f,
    .reverb_mix = 0.70f,
    .shimmer = 0.30f,
    .reverb_damp = 7000.0f,
    .reverb_mod_depth = 60.0f,
    .reverb_mod_rate = 0.45f,
    .jitter_cents = 5.0f,
    .jitter_rate = 14.0f,
    .smooth_breath = true,
    .stereo_width = 1.40f,
    .voicing_offset = 1,     // E goes up (next to D and Eb): low down this high pad sounded dull
  },
};

const int PRESET_COUNT = sizeof(PRESETS) / sizeof(PRESETS[0]);
