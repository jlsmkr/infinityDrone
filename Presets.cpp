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
//   WARM  classic warm synth pad (modelled on the reference recording)
//   AIR   wide, dark ensemble wash with a breath of shimmer (after the C/Am reference)
//   DEEP  underwater organ drone: low, hollow, muffled, rolling like waves
//   HALO  choir "aah": vowel-shaped harmonics, ensemble of many voices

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
  // Light, airy shimmer pad: thin at the bottom (just a quiet root and
  // fifth), an ensemble core of octaves and fifths around A4, each as two
  // pairs detuned +-9 cents, sus2/6 colours, and high octaves and fifths
  // as very narrow breathing noise bands (so they shimmer, but never sound
  // like organ pipes or hiss). Open hall with plenty of octave shimmer.
  {
    .name = "AIR",
    .partials = {
      { -24, 1,   -36.0f, 0.35f, 0.60f, 1.00f,    0.0f, 0.0f},  // A2
      { -17, 1,   -34.0f, 0.45f, 0.60f, 1.00f,    0.0f, 0.0f},  // E3
      { -12, 1,   -22.0f, 0.40f, 0.55f, 1.00f,   -9.0f, 0.0f},  // A3 (low)
      { -12, 1,   -22.0f, 0.60f, 0.55f, 1.00f,    9.0f, 0.0f},  // A3 (high)
      {  -5, 1,   -19.0f, 0.40f, 0.55f, 1.00f,   -9.0f, 0.0f},  // E4 (low)
      {  -5, 1,   -19.0f, 0.60f, 0.55f, 1.00f,    9.0f, 0.0f},  // E4 (high)
      {   0, 1,   -18.0f, 0.55f, 0.55f, 1.00f,   -9.0f, 0.0f},  // A4 (low)
      {   0, 1,   -18.0f, 0.75f, 0.55f, 1.00f,    9.0f, 0.0f},  // A4 (high)
      {   7, 1,   -20.0f, 0.60f, 0.55f, 1.00f,   -9.0f, 0.0f},  // E5 (low)
      {   7, 1,   -20.0f, 0.85f, 0.55f, 1.00f,    9.0f, 0.0f},  // E5 (high)
      {  12, 1,   -17.0f, 0.70f, 0.55f, 1.00f,   -9.0f, 0.0f},  // A5 (low)
      {  12, 1,   -17.0f, 0.95f, 0.55f, 1.00f,    9.0f, 0.0f},  // A5 (high)
      {   2, 1,   -30.0f, 0.50f, 0.50f, 1.00f,    0.0f, 0.0f},  // B4
      {   4, 1,   -34.0f, 0.60f, 0.50f, 1.00f,    0.0f, 0.0f},  // C#5
      {  14, 1,   -23.0f, 0.80f, 0.50f, 1.00f,    0.0f, 0.0f},  // B5
      {  19, 1,   -20.0f, 0.90f, 0.50f, 1.00f,    0.0f, 5.0f},  // E6
      {  24, 1,   -25.0f, 1.10f, 0.50f, 1.00f,    0.0f, 5.0f},  // A6
      {  26, 1,   -31.0f, 1.30f, 0.50f, 1.00f,    0.0f, 5.0f},  // B6
      {  31, 1,   -29.0f, 1.50f, 0.50f, 1.00f,    0.0f, 5.0f},  // E7
    },
    .partial_count = 19,
    .wander_db = 2.0f,
    .wander_rate = 0.15f,
    .drift_cents = 7.0f,
    .attack = 5.5f,
    .release = 6.5f,
    .reverb_time = 20.0f,
    .reverb_mix = 0.75f,
    .shimmer = 0.42f,
    .reverb_damp = 5500.0f,
    .reverb_mod_depth = 60.0f,
    .close_voicing = true,
  },
  // Underwater organ drone: low and hollow (odd harmonics), muffled, with a slow
  // resonance rolling through it like waves and a gentle sway in pitch.
  {
    .name = "DEEP",
    .partials = {
      {-36, 1,     -7.9f, 0.07f, 0.70f, 0.10f},  // A1
      {-24, 1,     -1.9f, 0.11f, 0.75f, 0.25f},  // A2
      {-24, 3,     -8.9f, 0.15f, 0.65f, 0.35f},  // E4 (3rd harmonic)
      {-24, 5,   -24.9f, 0.18f, 0.55f, 0.45f},  // C#5 (5th harmonic)
      {-24, 7,   -32.9f, 0.20f, 0.50f, 0.55f},  // G5 (7th harmonic)
      {-17, 1,     -5.9f, 0.09f, 0.75f, 0.30f},  // E3
      {-17, 3,   -13.9f, 0.13f, 0.65f, 0.40f},  // B4 (3rd harmonic)
      {-17, 5,   -33.9f, 0.16f, 0.55f, 0.50f},  // G#5 (5th harmonic)
      {-12, 1,    -9.9f, 0.12f, 0.70f, 0.40f},  // A3
      {-12, 3,   -22.9f, 0.17f, 0.60f, 0.50f},  // E5 (3rd harmonic)
      { -5, 1,   -16.9f, 0.14f, 0.60f, 0.55f},  // E4
    },
    .partial_count = 11,
    .wander_db = 2.00f,
    .wander_rate = 0.04f,
    .drift_cents = 2.00f,
    .attack = 8.00f,
    .release = 6.50f,
    .reverb_time = 14.00f,
    .reverb_mix = 0.62f,
    .shimmer = 0.00f,
    .sweep_db = 11.0f,       // a slow resonance rolls through 110..650 Hz like waves
    .sweep_low = 110.0f,
    .sweep_high = 650.0f,
    .sweep_rate = 0.06f,
    .warble_cents = 6.0f,    // the whole drone sways gently in pitch
    .warble_rate = 0.11f,
    .reverb_damp = 800.0f,   // muffled, as if heard through water
  },
  // Choir "aah": full harmonic series of E3, A3, E4, A4 shaped by vowel formants,
  // with fast ensemble beating like many singers.
  {
    .name = "HALO",
    .partials = {
      {-17, 1,  -13.1f, 1.88f, 0.55f, 0.60f},  // E3
      {-17, 2,  -18.6f, 2.52f, 0.55f, 0.80f},  // E4 (2nd harmonic)
      {-17, 3,  -20.5f, 1.40f, 0.55f, 0.80f},  // B4 (3rd harmonic)
      {-17, 4,  -14.0f, 1.56f, 0.55f, 0.80f},  // E5 (4th harmonic)
      {-17, 5,  -26.5f, 2.20f, 0.55f, 0.80f},  // G#5 (5th harmonic)
      {-12, 1,  -14.6f, 2.72f, 0.55f, 0.60f},  // A3
      {-12, 2,  -17.6f, 2.12f, 0.55f, 0.80f},  // A4 (2nd harmonic)
      {-12, 3,  -14.0f, 1.83f, 0.55f, 0.80f},  // E5 (3rd harmonic)
      {-12, 4,  -17.3f, 2.76f, 0.55f, 0.80f},  // A5 (4th harmonic)
      {-12, 5,  -31.7f, 1.27f, 0.55f, 0.80f},  // C#6 (5th harmonic)
      {-12, 6,  -26.3f, 2.57f, 0.55f, 0.80f},  // E6 (6th harmonic)
      {-12, 7,  -47.1f, 1.66f, 0.55f, 0.80f},  // G6 (7th harmonic)
      { -5, 1,  -15.6f, 1.43f, 0.55f, 0.60f},  // E4
      { -5, 2,  -10.0f, 1.39f, 0.55f, 0.80f},  // E5 (2nd harmonic)
      { -5, 3,  -20.2f, 1.69f, 0.55f, 0.80f},  // B5 (3rd harmonic)
      { -5, 4,  -26.2f, 2.51f, 0.55f, 0.80f},  // E6 (4th harmonic)
      { -5, 6,  -43.1f, 2.13f, 0.55f, 0.80f},  // B6 (6th harmonic)
      {  0, 1,  -14.6f, 2.22f, 0.55f, 0.60f},  // A4
      {  0, 2,  -13.3f, 1.80f, 0.55f, 0.80f},  // A5 (2nd harmonic)
      {  0, 3,  -26.3f, 2.08f, 0.55f, 0.80f},  // E6 (3rd harmonic)
      {  0, 4,  -40.3f, 1.30f, 0.55f, 0.80f},  // A6 (4th harmonic)
    },
    .partial_count = 21,
    .wander_db = 1.50f,
    .wander_rate = 0.15f,
    .drift_cents = 10.00f,
    .attack = 4.50f,
    .release = 5.50f,
    .reverb_time = 18.00f,
    .reverb_mix = 0.70f,
    .shimmer = 0.12f,
  },
};

const int PRESET_COUNT = sizeof(PRESETS) / sizeof(PRESETS[0]);
