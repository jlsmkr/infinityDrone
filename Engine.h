#pragma once
// The whole instrument: 3 pad slots (long crossfades between keys) -> shimmer
// reverb -> master. The UI only posts commands; the audio callback applies
// them at the start of the next block.
//
// CPU budget per sample at 48 kHz (Daisy Seed at 480 MHz = 10,000 cycles):
//   pads:   up to 32 partials (sine pairs and breath bands), computed in short
//           runs per voice; at most two pads sound at once (see HandleCommand)
//   reverb: 8 modulated delay lines in AXI RAM, diffusion, 2 pitch shifters
// The pads' state and the sine table live in DTCM (see InfinityDrone.ino and
// DSP.h), so the reverb's memory traffic can't push them out of the cache.
#include "Pad.h"
#include "ShimmerReverb.h"

#define PAD_SLOTS 3
#define MAX_BLOCK 256

class Engine {
 public:
  void Init(float sr, ReverbMemory* reverb_memory) {
    dsp::InitSineTable();
    for (int i = 0; i < PAD_SLOTS; i++) pads_[i].Init(sr, 0x1234567u + i * 7919u);
    for (int i = 0; i < 2; i++) staged_[i].Init(sr, 0x7654321u + i * 104729u);
    reverb_.Init(sr, reverb_memory);
    hp_l_.Init(30.0f, sr);
    hp_r_.Init(30.0f, sr);
    lp_l_.Init(9000.0f, sr);
    lp_r_.Init(9000.0f, sr);
    cmd_seq_ = seen_seq_ = 0;
    cmd_type_ = 0;
    cmd_preset_ = nullptr;
    cmd_midi_ = 69;
    current_slot_ = -1;
    mix_ = mix_target_ = 0.6f;
    master_ = 0.5f;
    width_ = width_target_ = 0.95f;
    side_hp_.Init(90.0f, sr);
  }

  // ---- called from loop() ----
  // The expensive set-up of the new pad happens here, outside the audio
  // callback, in one of two spare pads (the callback may still be copying
  // the other one). The callback then only copies it into a slot.
  void Play(const PadPreset* preset, int midi_root) {
    staged_[(cmd_seq_ + 1) & 1].Start(preset, midi_root);
    cmd_preset_ = preset;
    cmd_midi_ = midi_root;
    cmd_type_ = kCmdPlay;
    cmd_seq_ = cmd_seq_ + 1;  // written last: the audio side sees a complete command
  }
  void Stop() {
    cmd_type_ = kCmdStop;
    cmd_seq_ = cmd_seq_ + 1;
  }

  // true while any pad is still audible (also during the release after Stop)
  bool Sounding() const {
    for (int p = 0; p < PAD_SLOTS; p++) {
      if (!pads_[p].Silent()) return true;
    }
    return false;
  }

  // for tuning experiments (tools/): override the reverb's smear
  void SetReverbModulation(float depth, float rate) { reverb_.SetModulation(depth, rate); }
  void SetReverbDamping(float freq) { reverb_.SetDamping(freq); }

  // ---- called from the audio callback ----
  void Process(float* out_l, float* out_r, size_t size) {
    int seq = cmd_seq_;
    if (seq != seen_seq_) {
      seen_seq_ = seq;
      HandleCommand(seq);
    }
    while (size > 0) {
      size_t n = size > MAX_BLOCK ? MAX_BLOCK : size;
      ProcessBlock(out_l, out_r, n);
      out_l += n;
      out_r += n;
      size -= n;
    }
  }

 private:
  static const int kCmdPlay = 1;
  static const int kCmdStop = 2;
  static constexpr float kStopReverbTime = 7.0f;  // RT60 after Stop, seconds

  void ProcessBlock(float* out_l, float* out_r, size_t n) {
    memset(dry_l_, 0, n * sizeof(float));
    memset(dry_r_, 0, n * sizeof(float));
    for (int p = 0; p < PAD_SLOTS; p++) pads_[p].Process(dry_l_, dry_r_, n);
    reverb_.Process(dry_l_, dry_r_, wet_l_, wet_r_, n);

    for (size_t i = 0; i < n; i++) {
      mix_ += (mix_target_ - mix_) * 0.00002f;  // preset changes glide
      width_ += (width_target_ - width_) * 0.00002f;
      // equal-power dry/wet
      float wet = dsp::sin01(mix_ * 0.25f), dry = dsp::sin01(0.25f + mix_ * 0.25f);
      float l = dry_l_[i] * dry + wet_l_[i] * wet * 1.6f;
      float r = dry_r_[i] * dry + wet_r_[i] * wet * 1.6f;
      // bass in mono (safe on any PA), the rest wide
      float mid = 0.5f * (l + r), side = side_hp_.Hp(0.5f * (l - r)) * width_;
      l = lp_l_.Lp(hp_l_.Hp(mid + side)) * master_;
      r = lp_r_.Lp(hp_r_.Hp(mid - side)) * master_;
      out_l[i] = dsp::softClip(l);
      out_r[i] = dsp::softClip(r);
    }
  }

  void HandleCommand(int seq) {
    if (cmd_type_ == kCmdStop) {
      for (int p = 0; p < PAD_SLOTS; p++) pads_[p].Release();
      // let the hall die away sooner too (the next Play sets it back)
      reverb_.SetDecay(kStopReverbTime);
      return;
    }
    const PadPreset* preset = cmd_preset_;
    if (!preset) return;
    int slot = 0;  // the quietest slot, ideally a silent one
    for (int p = 1; p < PAD_SLOTS; p++) {
      if (pads_[p].Level() < pads_[slot].Level()) slot = p;
    }
    // The pad that was playing fades out slowly (the crossfade). Anything older
    // that is still fading goes away within 0.1 s, so that even when
    // the buttons are pressed in quick succession at most two pads sound at
    // once and the CPU load stays bounded.
    for (int p = 0; p < PAD_SLOTS; p++) {
      if (p == slot) continue;
      if (p == current_slot_) pads_[p].Release();
      else pads_[p].Release(0.1f);
    }
    pads_[slot].TakeOver(staged_[seq & 1]);
    current_slot_ = slot;
    reverb_.SetDecay(preset->reverb_time);
    reverb_.SetShimmer(preset->shimmer);
    reverb_.SetDamping(preset->reverb_damp > 0.0f ? preset->reverb_damp : 2500.0f);
    reverb_.SetModulation(preset->reverb_mod_depth > 0.0f ? preset->reverb_mod_depth : 140.0f,
                          preset->reverb_mod_rate > 0.0f ? preset->reverb_mod_rate : 0.55f);
    mix_target_ = dsp::clampf(preset->reverb_mix, 0.0f, 1.0f);
    width_target_ = preset->stereo_width > 0.0f ? dsp::clampf(preset->stereo_width, 0.0f, 2.0f) : 0.95f;
  }

  Pad pads_[PAD_SLOTS];
  Pad staged_[2];  // set up by Play() outside the callback
  ShimmerReverb reverb_;
  dsp::OnePole hp_l_, hp_r_, lp_l_, lp_r_, side_hp_;
  float dry_l_[MAX_BLOCK], dry_r_[MAX_BLOCK], wet_l_[MAX_BLOCK], wet_r_[MAX_BLOCK];
  float mix_, mix_target_, master_, width_, width_target_;
  int current_slot_;  // the slot started last

  volatile int cmd_seq_;
  int seen_seq_;
  volatile int cmd_type_;
  const PadPreset* volatile cmd_preset_;
  volatile int cmd_midi_;
};
