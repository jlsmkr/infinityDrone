#pragma once
// Small, dependency-free DSP building blocks (also compile on a desktop for
// offline rendering, see tools/render.cpp).
//
// No constructors / default member initializers on purpose: big objects may
// live in memory that is neither zeroed nor constructed at boot (DTCM, SDRAM).
// Everything is set up explicitly in Init().
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace dsp {

constexpr float kPi = 3.14159265358979f;
constexpr float kTwoPi = 6.28318530717959f;

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }
inline float mtof(float midi) { return 440.0f * powf(2.0f, (midi - 69.0f) / 12.0f); }
inline float dbToGain(float db) { return powf(10.0f, db / 20.0f); }

// Fast parabolic sine, phase in [0, 1). Used for LFOs and fades.
inline float sin01(float p) {
  float x = kPi - kTwoPi * p;  // sin(pi - 2 pi p) == sin(2 pi p)
  float y = 1.27323954f * x - 0.405284735f * x * fabsf(x);
  return 0.225f * (y * fabsf(y) - y) + y;
}

// Soft saturation (tanh Pade approximation), hard limited at +-1.
inline float softClip(float x) {
  if (x > 3.0f) return 1.0f;
  if (x < -3.0f) return -1.0f;
  float x2 = x * x;
  return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// ---------------------------------------------------------------------------
// Sine table oscillator: the workhorse of the additive pad. 2048-point table
// with linear interpolation -> distortion around -100 dB, ~15 cycles/sample.
constexpr int kSineBits = 14;  // 16384 entries: no interpolation needed
constexpr int kSineSize = 1 << kSineBits;
#if defined(ARDUINO_ARCH_STM32) && defined(STM32H7xx)
// On the Daisy the table lives in DTCM: zero-wait RAM right next to the core
// that the data cache can't evict (the reverb streams a lot of SDRAM through
// that cache). The linker script leaves DTCM unused; the table takes the first
// 64 KB, the engine sits right after it (see InfinityDrone.ino).
inline float* const g_sine_table = reinterpret_cast<float*>(0x20000000u);
#else
inline float g_sine_table[kSineSize + 1];
#endif

inline void InitSineTable() {
  for (int i = 0; i <= kSineSize; i++) g_sine_table[i] = sinf(kTwoPi * i / kSineSize);
}

struct SineOsc {
  uint32_t phase, inc;  // 32-bit phase accumulator wraps for free
  static uint32_t IncFor(float freq, float sr) { return (uint32_t)(freq / sr * 4294967296.0f); }
  float Process() {
    // a big table instead of interpolating a small one: half the work per
    // sample; the error stays about 70 dB below the tone (inaudible)
    float a = g_sine_table[phase >> (32 - kSineBits)];
    phase += inc;
    return a;
  }
};

// ---------------------------------------------------------------------------
struct Random {
  uint32_t state;
  void Seed(uint32_t s) { state = s ? s : 0x9E3779B9u; }
  uint32_t Next() {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
  }
  float Uni() { return (Next() >> 8) * (1.0f / 16777216.0f); }  // [0, 1)
  float Bi() { return Uni() * 2.0f - 1.0f; }                    // [-1, 1)
};

// Slow sine LFO.
struct Lfo {
  float phase, inc;
  void Init(float freq, float rate, float start_phase) {
    phase = start_phase;
    inc = freq / rate;
  }
  float Process() {
    phase += inc;
    if (phase >= 1.0f) phase -= 1.0f;
    return sin01(phase);
  }
};

// Smooth random wander in about [-1, 1]: a new random target every period,
// approached with two one-poles (no corners). Gives organic, unpredictable motion.
struct Wander {
  float v1, v2, target, coef;
  int counter, period;
  void Init(Random& rng, float rate_hz, float rate) {
    period = (int)(rate / rate_hz);
    if (period < 1) period = 1;
    counter = (int)(rng.Uni() * period);
    v1 = v2 = target = rng.Bi() * 0.5f;
    coef = 1.0f - expf(-kTwoPi * rate_hz / rate);
  }
  float Process(Random& rng) {
    if (--counter <= 0) {
      counter = period;
      target = rng.Bi();
    }
    v1 += (target - v1) * coef;
    v2 += (v1 - v2) * coef;
    return v2;
  }
};

struct OnePole {
  float z, a;
  void Init(float freq, float sr) {
    z = 0.0f;
    a = 1.0f - expf(-kTwoPi * freq / sr);
  }
  float Lp(float x) {
    z += a * (x - z);
    return z;
  }
  float Hp(float x) { return x - Lp(x); }
};

// Linear ramp shaped with an equal-power curve, so crossfades between two
// pads don't dip in loudness.
struct Fader {
  float level, target, step;
  void Init() { level = target = step = 0.0f; }
  void FadeTo(float t, float seconds, float sr) {
    target = t;
    float n = seconds * sr;
    step = n < 1.0f ? 1.0f : fabsf(target - level) / n;
    if (step <= 0.0f) step = 1.0f / sr;
  }
  float Process() {
    if (level < target) {
      level += step;
      if (level > target) level = target;
    } else if (level > target) {
      level -= step;
      if (level < target) level = target;
    }
    return sin01(level * 0.25f);  // sin(level * pi/2)
  }
  bool Silent() const { return level <= 0.0f && target <= 0.0f; }
};

// ---------------------------------------------------------------------------
// Delay line on an external power-of-two buffer (so buffers can sit in big RAM
// while the small state stays in fast RAM).
struct DelayLine {
  float* buf;
  uint32_t mask, w;
  void Init(float* memory, uint32_t size_pow2) {
    buf = memory;
    mask = size_pow2 - 1;
    w = 0;
    memset(buf, 0, size_pow2 * sizeof(float));
  }
  void Write(float x) {
    buf[w] = x;
    w = (w + 1) & mask;
  }
  float ReadInt(uint32_t delay) const { return buf[(w - delay) & mask]; }
  float Read(float delay) const {  // fractional, delay >= 1
    uint32_t d = (uint32_t)delay;
    float f = delay - (float)d;
    float a = buf[(w - d) & mask];
    float b = buf[(w - d - 1) & mask];
    return a + (b - a) * f;
  }
};

struct Allpass {
  DelayLine d;
  uint32_t len;
  float g;
  void Init(float* memory, uint32_t size_pow2, uint32_t length, float gain) {
    d.Init(memory, size_pow2);
    len = length < size_pow2 ? length : size_pow2 - 1;
    g = gain;
  }
  float Process(float x) {
    float delayed = d.ReadInt(len);
    float v = x + g * delayed;
    d.Write(v);
    return delayed - g * v;
  }
};

}  // namespace dsp
