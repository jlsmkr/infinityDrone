#pragma once
// Huge, soft stereo hall ("carpet") with optional octave-up shimmer in the
// feedback path.
//
//   in -> pre-delay -> diffusion (allpasses) -> 8-line FDN (modulated, damped)
//                                   ^                         |
//                                   +--- +12 pitch shift <----+   (shimmer)
//
// Householder feedback matrix (lossless, cheap). Each line has an allpass inside
// the loop (very dense, no echoes) and a strongly, randomly modulated tap: every
// pass detunes the tail a little more, so sustained notes get smeared into a
// wide, soft carpet - the sound of the big modulated reverbs used on worship pads.
// Damping and low cut inside the loop keep it dark and never muddy.
// The large buffers live in ReverbMemory, which the sketch puts into the
// internal AXI RAM (fast; it used to be the external SDRAM).
#include "DSP.h"

struct ReverbMemory {
  static const int kLines = 8;
  static const int kLineSize = 8192;
  static const int kDiffusers = 4;
  static const int kDiffSize = 1024;
  static const int kPreSize = 4096;
  static const int kShiftSize = 8192;
  static const int kLoopApSize = 1024;
  float lines[kLines][kLineSize];
  float diff[2][kDiffusers][kDiffSize];
  float predelay[kPreSize];
  float shift[2][kShiftSize];
  float loop_ap[kLines][kLoopApSize];
};

// Octave-up pitch shifter: two crossfading read heads over a delay buffer.
// Long windows sound smooth (no grainy "zzz"), which suits reverb tails.
struct OctaveShifter {
  dsp::DelayLine buf;
  float phase, window;
  dsp::OnePole hp, lp1, lp2;
  void Init(float* memory, uint32_t size, float window_samples, float sr) {
    buf.Init(memory, size);
    phase = 0.0f;
    window = window_samples;
    hp.Init(450.0f, sr);
    lp1.Init(3500.0f, sr);
    lp2.Init(3500.0f, sr);
  }
  float Process(float x) {
    buf.Write(x);
    phase += 1.0f / window;  // (ratio - 1) / window with ratio 2
    if (phase >= 1.0f) phase -= 1.0f;
    float pb = phase + 0.5f;
    if (pb >= 1.0f) pb -= 1.0f;
    float a = buf.Read(2.0f + (1.0f - phase) * window) * dsp::sin01(phase * 0.5f);
    float b = buf.Read(2.0f + (1.0f - pb) * window) * dsp::sin01(pb * 0.5f);
    float y = lp2.Lp(lp1.Lp(hp.Hp(a + b)));
    return dsp::softClip(y * 1.2f) * 0.8f;  // the loop can never run away
  }
};

class ShimmerReverb {
 public:
  void Init(float sr, ReverbMemory* mem) {
    sr_ = sr;
    decay_target_ = decay_ = 10.0f;
    dsp::Random rng;
    rng.Seed(0xC0FFEEu);
    float scale = sr / 48000.0f;

    // mutually prime lengths, 55..110 ms at 48 kHz -> big hall
    rng_.Seed(0xC0FFEEu);
    static const int kLengths[kLines] = {2659, 2963, 3299, 3593, 3967, 4337, 4801, 5279};
    static const int kLoopAp[kLines] = {347, 431, 523, 617, 701, 787, 859, 947};
    for (int i = 0; i < kLines; i++) {
      lines_[i].Init(mem->lines[i], ReverbMemory::kLineSize);
      len_[i] = kLengths[i] * scale;
      loop_ap_[i].Init(mem->loop_ap[i], ReverbMemory::kLoopApSize, (uint32_t)(kLoopAp[i] * scale), 0.5f);
      mod_rate_mul_[i] = 0.7f + 0.6f * rng.Uni();
      mod_[i].Init(0.5f, sr, rng.Uni());
      wander_[i].Init(rng_, 0.6f, sr);
      lowcut_[i].Init(140.0f, sr);
    }
    SetModulation(140.0f, 0.55f);
    mod_depth_ = mod_depth_target_;
    for (int i = 0; i < kLines; i++) damp_[i].Init(2500.0f, sr);

    static const int kDiff[kDiffusers] = {211, 157, 563, 409};
    for (int i = 0; i < kDiffusers; i++) {
      diff_l_[i].Init(mem->diff[0][i], ReverbMemory::kDiffSize, (uint32_t)(kDiff[i] * scale), 0.68f);
      diff_r_[i].Init(mem->diff[1][i], ReverbMemory::kDiffSize, (uint32_t)(kDiff[i] * 1.13f * scale), 0.68f);
    }

    predelay_.Init(mem->predelay, ReverbMemory::kPreSize);
    pre_l_ = (uint32_t)(0.030f * sr);
    pre_r_ = (uint32_t)(0.037f * sr);

    shift_l_.Init(mem->shift[0], ReverbMemory::kShiftSize, 6000.0f * scale, sr);
    shift_r_.Init(mem->shift[1], ReverbMemory::kShiftSize, 7300.0f * scale, sr);
    sh_l_ = sh_r_ = 0.0f;

    decay_target_ = decay_ = 10.0f;
    shimmer_target_ = shimmer_ = 0.0f;
    UpdateGains();
    ctrl_counter_ = 0;
  }

  // RT60 in seconds; changes glide smoothly
  void SetDecay(float seconds) { decay_target_ = dsp::clampf(seconds, 1.0f, 30.0f); }
  // 0 = none, 0.2 = subtle, 0.5 = a lot
  void SetShimmer(float amount) { shimmer_target_ = dsp::clampf(amount, 0.0f, 0.6f); }
  // depth in samples (at 48 kHz), rate in Hz: how much the tail gets smeared.
  // Deep, fast modulation detunes the echoes against each other, which makes
  // high pure tones wobble; bright presets use less. Depth changes glide.
  void SetModulation(float depth, float rate) {
    mod_depth_target_ = dsp::clampf(depth, 0.0f, 400.0f) * sr_ / 48000.0f;
    for (int i = 0; i < kLines; i++) mod_[i].inc = rate * mod_rate_mul_[i] / sr_;
  }
  // high frequencies die away faster than this (Hz)
  void SetDamping(float freq) {
    float c = 1.0f - expf(-dsp::kTwoPi * freq / sr_);
    for (int i = 0; i < kLines; i++) damp_[i].a = c;  // keep the filter state: no click
  }

  void Process(const float* in_l, const float* in_r, float* out_l, float* out_r, size_t size) {
    for (size_t n = 0; n < size; n++) {
      if (--ctrl_counter_ <= 0) {
        ctrl_counter_ = 64;
        decay_ += (decay_target_ - decay_) * 0.004f;
        shimmer_ += (shimmer_target_ - shimmer_) * 0.004f;
        if (mod_depth_ != mod_depth_target_) {
          // move the read heads slowly (<= 0.1 % speed change, ~2 cents)
          float step = 0.001f * 64.0f, diff = mod_depth_target_ - mod_depth_;
          mod_depth_ = fabsf(diff) <= step ? mod_depth_target_ : mod_depth_ + (diff > 0.0f ? step : -step);
        }
        UpdateGains();
      }

      predelay_.Write(0.5f * (in_l[n] + in_r[n]));
      float side = 0.5f * (in_l[n] - in_r[n]);
      float pl = predelay_.ReadInt(pre_l_) + side;
      float pr = predelay_.ReadInt(pre_r_) - side;

      float amt = shimmer_ * 1.5f;
      pl += sh_l_ * amt;
      pr += sh_r_ * amt;

      for (int i = 0; i < kDiffusers; i++) {
        pl = diff_l_[i].Process(pl);
        pr = diff_r_[i].Process(pr);
      }

      float x[kLines];
      float sum = 0.0f;
      for (int i = 0; i < kLines; i++) {
        // half sine, half random wander: smooth but never periodic
        float m = 0.5f * mod_[i].Process() + 0.5f * wander_[i].Process(rng_);
        float d = len_[i] + mod_depth_ * (1.0f + m);
        float v = lines_[i].Read(d) * gain_[i];
        v = loop_ap_[i].Process(lowcut_[i].Hp(damp_[i].Lp(v)));
        x[i] = v;
        sum += v;
      }

      float wl = (x[0] - x[2] + x[4] - x[6] + 0.5f * (x[1] + x[5])) * 0.4f;
      float wr = (x[1] - x[3] + x[5] - x[7] + 0.5f * (x[2] + x[6])) * 0.4f;
      out_l[n] = wl;
      out_r[n] = wr;

      float h = sum * (2.0f / kLines);
      for (int i = 0; i < kLines; i++) {
        float inject = (i & 1) ? pr : pl;
        if (i & 2) inject = -inject;
        lines_[i].Write(x[i] - h + inject * 0.5f);
      }

      bool on = shimmer_ > 0.0005f;
      sh_l_ = shift_l_.Process(on ? wl : 0.0f);
      sh_r_ = shift_r_.Process(on ? wr : 0.0f);
    }
  }

 private:
  static const int kLines = ReverbMemory::kLines;
  static const int kDiffusers = ReverbMemory::kDiffusers;

  void UpdateGains() {
    for (int i = 0; i < kLines; i++) {
      float loop = len_[i] + mod_depth_ + (float)loop_ap_[i].len;
      gain_[i] = powf(10.0f, -3.0f * loop / (decay_ * sr_));
    }
  }

  float sr_;
  dsp::DelayLine lines_[kLines];
  float len_[kLines], gain_[kLines];
  dsp::Lfo mod_[kLines];
  dsp::Wander wander_[kLines];
  dsp::Allpass loop_ap_[kLines];
  float mod_rate_mul_[kLines];
  dsp::Random rng_;
  dsp::OnePole damp_[kLines], lowcut_[kLines];
  float mod_depth_, mod_depth_target_;
  dsp::Allpass diff_l_[kDiffusers], diff_r_[kDiffusers];
  dsp::DelayLine predelay_;
  uint32_t pre_l_, pre_r_;
  OctaveShifter shift_l_, shift_r_;
  float sh_l_, sh_r_;
  float decay_, decay_target_, shimmer_, shimmer_target_;
  int ctrl_counter_;
};
