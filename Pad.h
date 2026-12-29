#pragma once
// Additive pad. A preset is a list of partials (sine tones) with measured
// levels, inspired by the pads heard in worship music. Each partial is a PAIR
// of sine oscillators, detuned by a few tenths of a hertz: the pair beats
// slowly, which is where the gentle "breathing" of the pad comes from. The two
// oscillators sit on opposite sides of the stereo field, so the beating also
// moves the sound between left and right.
//
// On top: slow random level wander per partial and a tiny pitch drift, so it
// never repeats. No harsh waveforms: the spectrum is what the preset says
// (plus the optional extras below: breath bands, sparkle, sweep, bubbles).
#include "DSP.h"
#include "Pictures.h"

#define MAX_PARTIALS 32

struct Partial {
  int8_t note;       // semitones relative to the selected key
  uint8_t harmonic;  // 1 = the note itself, 3 = its 3rd harmonic, ...
  float level_db;    // level relative to the loudest partial
  float beat_hz;     // detune between the two oscillators = beating speed
  float depth;       // 0..1: level of the 2nd oscillator = how deep it beats
  float width;       // 0..1 stereo spread of the pair
  float detune_cents; // detune of the whole pair (for ensemble-like spreads), default 0
  float breath_cents; // > 0: instead of the sine pair, a band of soft noise this wide
                      // (in cents) around the note: breathy, airy, not organ-like
  float twinkle_db;   // > 0: the partial flares up now and then and fades back, by up
                      // to this many dB (sparkling shimmer tones), default 0
};

struct PadPreset {
  char name[5];     // 4 chars
  Picture picture;  // stands for the sound on the display, see Pictures.h
  Partial partials[MAX_PARTIALS];
  uint8_t partial_count;
  float wander_db;    // slow random level movement per partial (+- dB)
  float wander_rate;  // how fast that movement is (Hz): 0.05 = breathing, 0.3 = twinkling
  float drift_cents;  // slow random pitch movement per partial (+- cents)
  float attack;       // fade-in seconds
  float release;      // fade-out seconds
  float reverb_time;  // RT60 seconds
  float reverb_mix;   // 0..1 wet share
  float shimmer;      // octave-up shimmer in the reverb, 0..0.5
  // Optional "underwater" movement (leave out = off):
  float sweep_db;     // a resonance that slowly wanders through the spectrum, boost in dB
  float sweep_low;    // ...between these two frequencies (Hz)
  float sweep_high;
  float sweep_rate;   // ...this fast (Hz), like slow waves
  float warble_cents; // the whole pad sways in pitch together (+- cents)
  float warble_rate;  // ...this fast (Hz)
  float reverb_damp;  // reverb high cut in Hz, 0 = default (2500 Hz)
  float reverb_mod_depth;  // reverb smear in samples, 0 = default (140); less for high, pure pads
  float reverb_mod_rate;   // ...and its speed in Hz, 0 = default (0.55)
  bool close_voicing;      // allow whole steps low down (clusters smeared by the reverb)
  float jitter_cents;      // fast random pitch flutter per oscillator (+- cents): turns each
                           // tone into a soft, breathy band without any noise; 0 = off
  float jitter_rate;       // ...how fast (Hz) at A2, faster higher up; 0 = default (16)
  bool smooth_breath;      // breath bands through two filter stages: they fall off twice as
                           // steeply, so no hiss is left high up around them
  float stereo_width;      // stereo width of the whole sound above ~90 Hz, 0 = default (0.95);
                           // above 1 the sides get louder than the middle. A mono sum is
                           // unaffected (it only contains the middle)
  float bubble_rate;       // > 0: now and then a few big air bubbles rise from the deep, one
                           // after the other and each a little higher (root, fifth, ninth of
                           // the key); this many times per minute on average. 0 = off
  float bubble_db;         // their level, like a partial's level_db
  int8_t voicing_offset;   // moves the octave break of the voicing (see ComputeVoicing):
                           // 0 = keys D and Eb go up, E .. Ab down; 1 = D .. E up, F .. Ab down
};

// ---- Voicing: keep the pad in the same register in every key ----
// The presets are written in A (MIDI 69). Each key is played in the octave
// closest to A, and single tones are re-voiced where they would clash:
//  - every tone stays within about half an octave of its place in A,
//    centred slightly below A: -5 .. +6 semitones
//  - no two tones closer than a whole step low down (that would rub), no
//    unisons, nothing absurdly high or low
// In A every shift is 0, so A sounds exactly as written.
static const int kHomeKey = 69;
static const int kVoicingMaxGroups = MAX_PARTIALS;

// rough loudness weight of a tone (A-weighting): low tones count less
inline float LoudnessWeight(float f) {
  float f2 = f * f;
  float num = 12194.0f * 12194.0f * f2 * f2;
  float den = (f2 + 20.6f * 20.6f) * sqrtf((f2 + 107.7f * 107.7f) * (f2 + 737.9f * 737.9f)) * (f2 + 12194.0f * 12194.0f);
  return num / den;
}

// gain that makes the pad as loud in every key as it is in A, as written:
// how loud a tone sounds depends on its height (low tones count less)
inline float VoicingGain(const PadPreset* p, int count, const int* shift) {
  bool moved = false;
  for (int i = 0; i < count; i++) moved |= shift[i] != 0;
  if (!moved) return 1.0f;  // the home key: exactly as written
  float home = 0.0f, now = 0.0f;
  for (int i = 0; i < count; i++) {
    const Partial& q = p->partials[i];
    float a = dsp::dbToGain(q.level_db), h = (float)(q.harmonic ? q.harmonic : 1);
    float w0 = LoudnessWeight(dsp::mtof((float)(kHomeKey + q.note)) * h);
    float w1 = LoudnessWeight(dsp::mtof((float)(kHomeKey + q.note + shift[i])) * h);
    home += a * a * w0 * w0;
    now += a * a * w1 * w1;
  }
  return now > 0.0f ? dsp::clampf(sqrtf(home / now), 0.5f, 2.0f) : 1.0f;
}

// Keys that sit above A push the top tones into the range where the ear is
// most sensitive (2 - 5 kHz), and the pad gets shrill. So a high tone gets
// quieter when it is moved up: kHighCutStep dB per semitone, at most
// kHighCutMax. This starts at 700 Hz and is fully there from 1.8 kHz on.
// Tones that stay in place or move down are left alone, so A sounds as written.
static constexpr float kHighCutStep = 1.3f;
static constexpr float kHighCutMax = 4.5f;
inline float HighCutGain(float freq, int shift) {
  if (shift <= 0) return 1.0f;
  float x = dsp::clampf(log2f(freq / 700.0f) / log2f(1800.0f / 700.0f), 0.0f, 1.0f);
  float cut = dsp::clampf(kHighCutStep * (float)shift, 0.0f, kHighCutMax);
  return dsp::dbToGain(-cut * x);
}

// shift[i] = semitones for partial i when playing in midi_root
inline void ComputeVoicing(const PadPreset* p, int count, int midi_root, int* shift) {
  int k = midi_root - kHomeKey;
  // groups: partials that share a fundamental move together
  int g_note[kVoicingMaxGroups], g_shift[kVoicingMaxGroups], ng = 0;
  bool g_bass[kVoicingMaxGroups];
  float g_energy[kVoicingMaxGroups];
  int group_of[MAX_PARTIALS];
  for (int i = 0; i < count; i++) {
    int n = p->partials[i].note, g = 0;
    while (g < ng && g_note[g] != n) g++;
    if (g == ng) { g_note[ng] = n; g_energy[ng] = 0.0f; ng++; }
    float a = dsp::dbToGain(p->partials[i].level_db);
    g_energy[g] += a * a;
    group_of[i] = g;
  }
  // strongest groups first: they get the first pick of octaves below
  int order[kVoicingMaxGroups];
  for (int g = 0; g < ng; g++) order[g] = g;
  for (int a = 1; a < ng; a++)
    for (int b = a; b > 0 && g_energy[order[b]] > g_energy[order[b - 1]]; b--) {
      int t = order[b]; order[b] = order[b - 1]; order[b - 1] = t;
    }
  for (int j = 0; j < ng; j++) {
    int g = order[j];
    bool bass = (((g_note[g] % 12) + 12) % 12 == 0) && g_note[g] <= -24;  // root at A2 or below
    // shift = theta .. theta + 11 = -5 .. +6: every tone stays within about
    // half an octave of where it is in A (D and Eb go up, E .. Ab down).
    // A preset's voicing_offset moves that window (1: -4 .. +7, E goes up too).
    // (Letting tones flip at different keys kept the average height but put
    // the top voices up to an octave higher than in A, which sounded shrill.)
    g_bass[g] = bass;
    int theta = -5 + p->voicing_offset;
    int r = ((k - theta) % 12 + 12) % 12;
    g_shift[g] = theta + r;
  }
  // Place the tones one by one, strongest first. Each takes its preferred
  // octave unless that breaks a rule against the tones already placed; then
  // the octave towards home, then the other one.
  int bass_low = 1000;  // the lowest bass root: nothing may sound below it
  bool placed[kVoicingMaxGroups];
  for (int g = 0; g < ng; g++) {
    placed[g] = g_bass[g];
    int m = kHomeKey + g_note[g] + g_shift[g];
    if (g_bass[g] && m < bass_low) bass_low = m;
  }
  for (int j = 0; j < ng; j++) {
    int g = order[j];
    if (g_bass[g]) continue;
    int pref = g_shift[g];
    int toward = pref > 0 ? -12 : 12;
    int cand[4] = {pref, pref + toward, pref - toward, pref + 2 * toward};
    int fallback = pref;
    bool have_fallback = false;
    for (int c = 0; c < 4; c++) {
      int m = kHomeKey + g_note[g] + cand[c];
      bool ok = m > bass_low && m >= 28 && m <= 106;  // above the bass, ~41 Hz .. ~3.7 kHz
      if (ok && !have_fallback) { fallback = cand[c]; have_fallback = true; }
      for (int h = 0; h < ng && ok; h++) {
        if (!placed[h]) continue;
        int mh = kHomeKey + g_note[h] + g_shift[h];
        int d = m > mh ? m - mh : mh - m;
        if (d == 0) ok = false;                           // unison
        if (d <= 2 && (m < 64 || mh < 64) && !p->close_voicing) ok = false;  // whole step below E4 rubs
      }
      if (ok) { g_shift[g] = cand[c]; have_fallback = false; fallback = cand[c]; break; }
    }
    g_shift[g] = fallback;  // nothing fits all rules: at least stay in range, above the bass
    placed[g] = true;
  }
  for (int i = 0; i < count; i++) shift[i] = g_shift[group_of[i]];
}

class Pad {
 public:
  void Init(float sr, uint32_t seed) {
    sr_ = sr;
    rng_.Seed(seed);
    mod_rng_.Seed(seed ^ 0xA5A5A5A5u);
    noise_rng_.Seed(seed ^ 0x5A5A5A5Au);
    bubble_rng_.Seed(seed ^ 0x3C3C3C3Cu);
    bubble_rate_ = 0.0f;
    stream_left_ = 0;
    for (int b = 0; b < kBubbles; b++) bubbles_[b].on = false;
    nl1_ = nl2_ = nr1_ = nr2_ = 0.0f;
    n_sine_ = n_noise_ = 0;
    fader_.Init();
    count_ = 0;
    ctrl_counter_ = 0;
    release_ = 8.0f;
    sweep_k_ = warble_depth_ = 0.0f;
  }

  // Set up a sound in a key and fade it in. The engine only calls this on a
  // silent slot, so the retune can't click.
  void Start(const PadPreset* p, int midi_root) {
    count_ = p->partial_count > MAX_PARTIALS ? MAX_PARTIALS : p->partial_count;
    n_sine_ = n_noise_ = 0;
    release_ = p->release;
    const float ctrl_rate = sr_ / kCtrlRate;

    // pad-wide "underwater" modulation (own random generator, so presets
    // without it sound exactly as before)
    sweep_k_ = p->sweep_db > 0.0f ? dsp::dbToGain(p->sweep_db) - 1.0f : 0.0f;
    if (sweep_k_ > 0.0f) {
      sweep_lo_ = log2f(p->sweep_low > 20.0f ? p->sweep_low : 20.0f);
      sweep_hi_ = log2f(p->sweep_high > p->sweep_low ? p->sweep_high : p->sweep_low * 2.0f);
      sweep_lfo_.Init(p->sweep_rate, ctrl_rate, mod_rng_.Uni());
      sweep_wander_.Init(mod_rng_, p->sweep_rate * 2.0f, ctrl_rate);
    }
    warble_depth_ = p->warble_cents * 0.000578f;
    if (warble_depth_ > 0.0f) {
      warble_lfo_.Init(p->warble_rate, ctrl_rate, mod_rng_.Uni());
      warble_wander_.Init(mod_rng_, p->warble_rate * 1.7f, ctrl_rate);
    }
    int shift[MAX_PARTIALS];
    ComputeVoicing(p, count_, midi_root, shift);
    const float voicing_gain = VoicingGain(p, count_, shift);
    for (int i = 0; i < count_; i++) {
      const Partial& src = p->partials[i];
      Voice& v = voices_[i];
      float freq = dsp::mtof((float)(kHomeKey + src.note + shift[i]) + src.detune_cents * 0.01f) *
                   (float)(src.harmonic ? src.harmonic : 1);
      if (freq > sr_ * 0.45f) freq = sr_ * 0.45f;
      // the main oscillator stays exactly in tune; the second one sits
      // beat_hz above or below it (random side, so not all lean the same way)
      float beat = src.beat_hz * (rng_.Uni() < 0.5f ? -1.0f : 1.0f);
      v.base_a = freq / sr_ * 4294967296.0f;
      v.base_b = (freq + beat) / sr_ * 4294967296.0f;
      v.a.phase = rng_.Next();  // random phases: no "zap" at the start
      v.b.phase = rng_.Next();
      v.a.inc = (uint32_t)v.base_a;
      v.b.inc = (uint32_t)v.base_b;

      float level = dsp::dbToGain(src.level_db) * HighCutGain(freq, shift[i]);
      float depth = dsp::clampf(src.depth, 0.0f, 1.0f);
      // keep the pair's average power equal to the partial's level
      float norm = kPartialGain * level / sqrtf(1.0f + depth * depth) * voicing_gain;
      v.amp_a = norm;
      v.amp_b = norm * depth;

      // opposite pan positions; constant power; alternate sides per partial
      float pan = dsp::clampf(src.width, 0.0f, 1.0f) * ((i & 1) ? -1.0f : 1.0f);
      float ang_a = (1.0f + pan) * 0.25f * dsp::kPi;
      float ang_b = (1.0f - pan) * 0.25f * dsp::kPi;
      v.pan_al = cosf(ang_a) * 1.41421f;
      v.pan_ar = sinf(ang_a) * 1.41421f;
      v.pan_bl = cosf(ang_b) * 1.41421f;
      v.pan_br = sinf(ang_b) * 1.41421f;

      v.wander_depth = p->wander_db * 0.115f;  // dB -> approx. linear factor
      v.drift_depth = p->drift_cents * 0.000578f;  // cents -> ratio
      v.level_wander.Init(rng_, p->wander_rate * (0.6f + 0.8f * rng_.Uni()), ctrl_rate);
      v.pitch_wander.Init(rng_, 0.08f + 0.08f * rng_.Uni(), ctrl_rate);
      // fast flutter, separate for both oscillators of the pair (they sit on
      // opposite sides, so this also widens the stereo image)
      // Rate and depth are given for A2 (110 Hz). Higher tones flutter faster
      // and a little less deep, so every tone gets a band of about the same
      // width in cents, like the voices of a big string or synth ensemble.
      v.jitter_depth = 0.0f;
      if (p->jitter_cents > 0.0f) {
        float rel = freq / 110.0f;
        v.jitter_depth = p->jitter_cents * 0.000578f * powf(rel, -0.15f);
        float jr = (p->jitter_rate > 0.0f ? p->jitter_rate : 16.0f) * powf(rel, 0.6f);
        v.jitter_a.Init(rng_, jr * (0.7f + 0.6f * rng_.Uni()), ctrl_rate);
        v.jitter_b.Init(rng_, jr * (0.7f + 0.6f * rng_.Uni()), ctrl_rate);
      }
      v.ga_l = v.ga_r = v.gb_l = v.gb_r = 0.0f;
      v.octave = log2f(freq);
      // sparkle: a slow random swell, mostly quiet, now and then up to full level
      v.twinkle = src.twinkle_db > 0.0f ? src.twinkle_db * 0.115129f : 0.0f;  // dB -> ln
      if (v.twinkle > 0.0f) v.twinkle_wander.Init(rng_, 0.35f + 0.3f * rng_.Uni(), ctrl_rate);

      if (src.breath_cents > 0.0f) {
        // band of noise instead of the sine pair (RBJ band-pass, 0 dB peak)
        float w0 = dsp::kTwoPi * freq / sr_;
        float bw = src.breath_cents / 1200.0f;  // octaves
        float alpha = sinf(w0) * sinhf(0.34657359f * bw * w0 / sinf(w0));
        float a0 = 1.0f + alpha;
        v.bp_b0 = alpha / a0;
        v.bp_a1 = -2.0f * cosf(w0) / a0;
        v.bp_a2 = (1.0f - alpha) / a0;
        // power gain for white noise: exactly alpha / (1 + alpha) = b0 for this filter;
        // two stages in a row (smooth_breath) have about half that power
        v.two_stage = p->smooth_breath;
        float power = v.two_stage ? v.bp_b0 * 0.5f : v.bp_b0;
        // same loudness as the sine pair would have: rms = gain * level / sqrt(2)
        float amp = kPartialGain * level * voicing_gain * 0.70710678f / sqrtf(power > 1e-12f ? power : 1e-12f);
        v.amp_a = v.amp_b = amp;
        v.pan_al = v.pan_br = 1.0f;  // left noise left, right noise right: fully wide
        v.pan_ar = v.pan_bl = 0.0f;
        v.yl1 = v.yl2 = v.yr1 = v.yr2 = 0.0f;
        v.zl1 = v.zl2 = v.zr1 = v.zr2 = 0.0f;
        noise_idx_[n_noise_++] = i;
      } else {
        sine_idx_[n_sine_++] = i;
      }
    }
    // rising air bubbles (own random generator: presets without them are unchanged)
    bubble_rate_ = p->bubble_rate;
    bubble_amp_ = kPartialGain * dsp::dbToGain(p->bubble_db) * voicing_gain;
    bubble_root_ = 50 + ((midi_root - 50) % 12 + 12) % 12;  // the key's root in D3 .. C#4
    bubble_ka_ = 1.0f - expf(-1.0f / (0.004f * sr_));      // 4 ms soft onset
    bubble_timer_ = bubble_rate_ > 0.0f ? 3.0f + 5.0f * bubble_rng_.Uni() : 0.0f;
    stream_left_ = 0;
    stream_step_ = 0;
    stream_timer_ = 0.0f;
    for (int b = 0; b < kBubbles; b++) bubbles_[b].on = false;

    ctrl_counter_ = 0;
    attack_ = p->attack;
    fader_.FadeTo(1.0f, p->attack, sr_);
  }

  // Start() is too slow for the audio callback: with ~30 partials it calls
  // powf/sinf/expf hundreds of times and can take longer than one audio block
  // (1 ms), and the output crackles. So the engine runs Start() on a spare pad
  // outside the callback, and the callback only copies the result over.
  // The fade and the random generators of this pad are kept.
  void TakeOver(const Pad& s) {
    count_ = s.count_;
    release_ = s.release_;
    attack_ = s.attack_;
    sweep_k_ = s.sweep_k_;
    sweep_lo_ = s.sweep_lo_;
    sweep_hi_ = s.sweep_hi_;
    warble_depth_ = s.warble_depth_;
    sweep_lfo_ = s.sweep_lfo_;
    warble_lfo_ = s.warble_lfo_;
    sweep_wander_ = s.sweep_wander_;
    warble_wander_ = s.warble_wander_;
    for (int i = 0; i < count_; i++) voices_[i] = s.voices_[i];
    n_sine_ = s.n_sine_;
    n_noise_ = s.n_noise_;
    for (int i = 0; i < n_sine_; i++) sine_idx_[i] = s.sine_idx_[i];
    for (int i = 0; i < n_noise_; i++) noise_idx_[i] = s.noise_idx_[i];
    bubble_rate_ = s.bubble_rate_;
    bubble_amp_ = s.bubble_amp_;
    bubble_root_ = s.bubble_root_;
    bubble_ka_ = s.bubble_ka_;
    bubble_timer_ = s.bubble_timer_;
    stream_left_ = 0;
    for (int b = 0; b < kBubbles; b++) bubbles_[b].on = false;
    ctrl_counter_ = 0;
    fader_.FadeTo(1.0f, attack_, sr_);
  }

  void Release() { fader_.FadeTo(0.0f, release_, sr_); }
  void Release(float seconds) { fader_.FadeTo(0.0f, seconds, sr_); }
  bool Silent() const { return fader_.Silent(); }
  float Level() const { return fader_.level; }

  // Renders in short runs between two control updates (at most kCtrlRate
  // samples). Within a run every voice is computed for the whole run at once,
  // so its phases, gains and filter states stay in CPU registers instead of
  // being loaded and stored for every sample. The result is the same as
  // computing sample by sample, but it needs about half the CPU, which
  // matters during a crossfade, when two big pads sound at once.
  void Process(float* out_l, float* out_r, size_t size) {
    if (fader_.Silent()) return;
    size_t n = 0;
    while (n < size) {
      if (--ctrl_counter_ <= 0) {
        ctrl_counter_ = kCtrlRate;
        UpdateControl();
      }
      // the next ctrl_counter_ samples need no control update
      size_t len = size - n;
      if (len > (size_t)ctrl_counter_) len = (size_t)ctrl_counter_;
      ctrl_counter_ -= (int)len - 1;
      RenderRun(out_l + n, out_r + n, len);
      n += len;
    }
  }

 private:
  void RenderRun(float* out_l, float* out_r, size_t len) {
    float l[kCtrlRate], r[kCtrlRate];
    for (size_t k = 0; k < len; k++) l[k] = r[k] = 0.0f;
    for (int i = 0; i < n_sine_; i++) {
      Voice& v = voices_[sine_idx_[i]];
      dsp::SineOsc a = v.a, b = v.b;
      const float ga_l = v.ga_l, ga_r = v.ga_r, gb_l = v.gb_l, gb_r = v.gb_r;
      #pragma GCC unroll 4
      for (size_t k = 0; k < len; k++) {
        float sa = a.Process();
        float sb = b.Process();
        l[k] += sa * ga_l + sb * gb_l;
        r[k] += sa * ga_r + sb * gb_r;
      }
      v.a = a;
      v.b = b;
    }
    if (n_noise_ > 0) {
      // two independent white noises (unit variance), the same for every
      // breath voice; each voice's band-pass only needs x[n] - x[n-2]
      float dl[kCtrlRate], dr[kCtrlRate];
      for (size_t k = 0; k < len; k++) {
        float xl = noise_rng_.Bi() * 1.7320508f, xr = noise_rng_.Bi() * 1.7320508f;
        dl[k] = xl - nl2_;
        dr[k] = xr - nr2_;
        nl2_ = nl1_; nl1_ = xl;
        nr2_ = nr1_; nr1_ = xr;
      }
      for (int i = 0; i < n_noise_; i++) {
        Voice& v = voices_[noise_idx_[i]];
        const float b0 = v.bp_b0, a1 = v.bp_a1, a2 = v.bp_a2;
        const float gl = v.ga_l, gr = v.gb_r;
        float yl1 = v.yl1, yl2 = v.yl2, yr1 = v.yr1, yr2 = v.yr2;
        if (v.two_stage) {
          float zl1 = v.zl1, zl2 = v.zl2, zr1 = v.zr1, zr2 = v.zr2;
          #pragma GCC unroll 4
          for (size_t k = 0; k < len; k++) {
            float yl = b0 * dl[k] - a1 * yl1 - a2 * yl2;
            float yr = b0 * dr[k] - a1 * yr1 - a2 * yr2;
            float el = yl - yl2, er = yr - yr2;  // input difference for stage 2
            yl2 = yl1; yl1 = yl;
            yr2 = yr1; yr1 = yr;
            float zl = b0 * el - a1 * zl1 - a2 * zl2;
            float zr = b0 * er - a1 * zr1 - a2 * zr2;
            zl2 = zl1; zl1 = zl;
            zr2 = zr1; zr1 = zr;
            l[k] += zl * gl;
            r[k] += zr * gr;
          }
          v.zl1 = zl1; v.zl2 = zl2; v.zr1 = zr1; v.zr2 = zr2;
        } else {
          #pragma GCC unroll 4
          for (size_t k = 0; k < len; k++) {
            float yl = b0 * dl[k] - a1 * yl1 - a2 * yl2;
            float yr = b0 * dr[k] - a1 * yr1 - a2 * yr2;
            yl2 = yl1; yl1 = yl;
            yr2 = yr1; yr1 = yr;
            l[k] += yl * gl;
            r[k] += yr * gr;
          }
        }
        v.yl1 = yl1; v.yl2 = yl2; v.yr1 = yr1; v.yr2 = yr2;
      }
    }
    for (int j = 0; j < kBubbles; j++) {
      Bubble& b = bubbles_[j];
      if (!b.on) continue;
      dsp::SineOsc o = b.osc;
      float att = b.att, dec = b.dec;
      const float ka = bubble_ka_, kd = b.kdec, gl = b.gl, gr = b.gr;
      for (size_t k = 0; k < len; k++) {
        att += (1.0f - att) * ka;
        dec *= kd;
        float s = o.Process() * att * dec;
        l[k] += s * gl;
        r[k] += s * gr;
      }
      b.osc = o;
      b.att = att;
      b.dec = dec;
      if (dec < 0.0005f) b.on = false;
    }
    for (size_t k = 0; k < len; k++) {
      float fade = fader_.Process();
      out_l[k] += l[k] * fade;
      out_r[k] += r[k] * fade;
    }
  }

  static const int kCtrlRate = 32;  // control updates every 32 samples
  static constexpr float kPartialGain = 0.19f;  // headroom: ~20 partials add up

  struct Voice {
    dsp::SineOsc a, b;
    float base_a, base_b;            // phase increments without drift
    float amp_a, amp_b;              // static levels
    float pan_al, pan_ar, pan_bl, pan_br;
    float ga_l, ga_r, gb_l, gb_r;    // current gains (level * wander * pan)
    float wander_depth, drift_depth;
    float octave;                    // log2 of the frequency, for the sweep
    dsp::Wander level_wander, pitch_wander;
    float jitter_depth;
    dsp::Wander jitter_a, jitter_b;
    float twinkle;                   // sparkle depth (ln units), 0 = off
    dsp::Wander twinkle_wander;
    // breath voices: band-pass filter (constant peak gain) and its state, L and R
    float bp_b0, bp_a1, bp_a2;
    float yl1, yl2, yr1, yr2;
    bool two_stage;                  // second filter stage (smooth_breath)
    float zl1, zl2, zr1, zr2;
  };

  // A big bubble: a soft sine "bloop" that glides up into its note and dies
  // away in about a quarter of a second.
  struct Bubble {
    dsp::SineOsc osc;
    float inc, target_inc;  // gliding phase increment
    float att, dec, kdec;   // onset and decay envelopes
    float gl, gr;           // level and pan
    bool on;
  };
  static const int kBubbles = 3;

  void SpawnBubble() {
    static const int kSteps[] = {0, 7, 12, 14, 19, 24};  // root, fifth, octave, ninth, ...
    int step = stream_step_ > 5 ? 5 : stream_step_;
    int slot = 0;  // a free slot, else the quietest one
    for (int j = 0; j < kBubbles; j++) {
      if (!bubbles_[j].on) { slot = j; break; }
      if (bubbles_[j].dec < bubbles_[slot].dec) slot = j;
    }
    Bubble& b = bubbles_[slot];
    float f = dsp::mtof((float)(bubble_root_ + kSteps[step]));
    b.target_inc = f / sr_ * 4294967296.0f;
    b.inc = b.target_inc * 0.78f;  // starts lower and glides up
    b.osc.inc = (uint32_t)b.inc;
    b.osc.phase = 0;
    b.att = 0.0f;
    b.dec = 1.0f;
    // lower bubbles are bigger and ring a little longer
    float tau = (0.05f + 0.05f * bubble_rng_.Uni()) * (1.0f + 0.6f * (5 - step) / 5.0f);
    b.kdec = expf(-1.0f / (tau * sr_));
    float amp = bubble_amp_ * (0.6f + 0.4f * bubble_rng_.Uni());
    float pan = 0.2f + 0.6f * bubble_rng_.Uni();
    b.gl = amp * sqrtf(1.0f - pan);
    b.gr = amp * sqrtf(pan);
    b.on = true;
  }

  void UpdateBubbles() {
    const float dt = kCtrlRate / sr_;
    if (stream_left_ > 0) {
      stream_timer_ -= dt;
      if (stream_timer_ <= 0.0f) {
        SpawnBubble();
        stream_left_--;
        stream_step_ += bubble_rng_.Uni() < 0.3f ? 2 : 1;
        stream_timer_ = 0.16f + 0.34f * bubble_rng_.Uni();
      }
    } else {
      bubble_timer_ -= dt;
      if (bubble_timer_ <= 0.0f) {
        stream_left_ = 3 + (int)(bubble_rng_.Next() % 3u);  // 3..5 bubbles
        stream_step_ = (int)(bubble_rng_.Next() % 2u);
        stream_timer_ = 0.0f;
        bubble_timer_ = 60.0f / bubble_rate_ * (0.5f + bubble_rng_.Uni());
      }
    }
    const float glide = 1.0f - expf(-dt / 0.03f);
    for (int j = 0; j < kBubbles; j++) {
      Bubble& b = bubbles_[j];
      if (!b.on) continue;
      b.inc += (b.target_inc - b.inc) * glide;
      b.osc.inc = (uint32_t)b.inc;
    }
  }

  void UpdateControl() {
    if (bubble_rate_ > 0.0f) UpdateBubbles();
    // wave-like resonance: centre position in octaves
    float centre = 0.0f;
    if (sweep_k_ > 0.0f) {
      float m = 0.75f * sweep_lfo_.Process() + 0.25f * sweep_wander_.Process(mod_rng_);
      centre = sweep_lo_ + (sweep_hi_ - sweep_lo_) * (0.5f + 0.5f * m);
    }
    float sway = 1.0f;
    if (warble_depth_ > 0.0f) {
      sway += warble_depth_ * (0.7f * warble_lfo_.Process() + 0.3f * warble_wander_.Process(mod_rng_));
    }
    for (int i = 0; i < count_; i++) {
      Voice& v = voices_[i];
      float g = 1.0f + v.wander_depth * v.level_wander.Process(rng_);
      if (v.twinkle > 0.0f) {
        float t = v.twinkle_wander.Process(rng_);  // about -1..1
        g *= expf(v.twinkle * (t - 1.0f));         // -twinkle*2 .. 0 dB
      }
      if (sweep_k_ > 0.0f) {
        float x = (v.octave - centre) * (1.0f / 0.6f);  // ~1 octave wide bump
        g *= (1.0f + sweep_k_ / (1.0f + x * x)) / (1.0f + sweep_k_ * 0.35f);
      }
      float ga = v.amp_a * g, gb = v.amp_b * g;
      v.ga_l = ga * v.pan_al;
      v.ga_r = ga * v.pan_ar;
      v.gb_l = gb * v.pan_bl;
      v.gb_r = gb * v.pan_br;
      // slow pitch drift: widens each partial a little, like a gentle chorus
      float drift = (1.0f + v.drift_depth * v.pitch_wander.Process(rng_)) * sway;
      float drift_a = drift, drift_b = drift;
      if (v.jitter_depth > 0.0f) {
        drift_a *= 1.0f + v.jitter_depth * v.jitter_a.Process(rng_);
        drift_b *= 1.0f + v.jitter_depth * v.jitter_b.Process(rng_);
      }
      v.a.inc = (uint32_t)(v.base_a * drift_a);
      v.b.inc = (uint32_t)(v.base_b * drift_b);
    }
  }

  float sr_;
  dsp::Random rng_, mod_rng_, noise_rng_;
  dsp::Fader fader_;
  float sweep_k_, sweep_lo_, sweep_hi_, warble_depth_;
  dsp::Lfo sweep_lfo_, warble_lfo_;
  dsp::Wander sweep_wander_, warble_wander_;
  Voice voices_[MAX_PARTIALS];
  int count_;
  int sine_idx_[MAX_PARTIALS], n_sine_;    // voices rendered as sine pairs
  int noise_idx_[MAX_PARTIALS], n_noise_;  // voices rendered as noise bands
  float nl1_, nl2_, nr1_, nr2_;            // input history of the two noise sources
  int ctrl_counter_;
  float release_, attack_;
  dsp::Random bubble_rng_;
  float bubble_rate_, bubble_amp_, bubble_ka_, bubble_timer_, stream_timer_;
  int bubble_root_, stream_left_, stream_step_;
  Bubble bubbles_[kBubbles];
};
