// Renders a set of listening examples into outdir:
//   clang++ -std=c++20 -O2 -I.. demos.cpp ../Presets.cpp -o demos && ./demos ../renders/demos
#include <cstdio>
#include <cstring>
#include <vector>
#include "Engine.h"
#include "Presets.h"

namespace {

const int kSr = 48000;

// MIDI notes as the pedal offers them (C#4 .. C5)
enum { Cs = 61, D = 62, Ds = 63, E = 64, F = 65, Fs = 66, G = 67, Gs = 68, A = 69, As = 70, B = 71, C = 72 };

struct Event {
  float time;
  const char* preset;  // nullptr = stop
  int midi;
};

const PadPreset* Find(const char* name) {
  for (int i = 0; i < PRESET_COUNT; i++)
    if (strcmp(PRESETS[i].name, name) == 0) return &PRESETS[i];
  return &PRESETS[0];
}

void WriteWav(const char* path, const std::vector<float>& l, const std::vector<float>& r) {
  FILE* f = fopen(path, "wb");
  if (!f) {
    printf("cannot write %s\n", path);
    return;
  }
  uint32_t n = (uint32_t)l.size(), data = n * 4, riff = 36 + data, sr = kSr, br = kSr * 4, fmt = 16;
  uint16_t pcm = 1, ch = 2, ba = 4, bits = 16;
  fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
  fwrite(&fmt, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f);
  fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
  fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
  for (uint32_t i = 0; i < n; i++) {
    int16_t s[2] = {(int16_t)(dsp::clampf(l[i], -1, 1) * 32767), (int16_t)(dsp::clampf(r[i], -1, 1) * 32767)};
    fwrite(s, 2, 2, f);
  }
  fclose(f);
}

void Render(const char* outdir, const char* file, const std::vector<Event>& events, float length) {
  static Engine engine;
  static ReverbMemory memory;
  engine.Init(kSr, &memory);
  size_t n = (size_t)(length * kSr);
  std::vector<float> L(n), R(n);
  size_t ev = 0;
  float peak = 0.0f;
  for (size_t i = 0; i < n; i += 48) {
    float t = (float)i / kSr;
    while (ev < events.size() && t >= events[ev].time) {
      if (events[ev].preset) engine.Play(Find(events[ev].preset), events[ev].midi);
      else engine.Stop();
      ev++;
    }
    size_t len = n - i < 48 ? n - i : 48;
    engine.Process(&L[i], &R[i], len);
  }
  for (size_t i = 0; i < n; i++) peak = fmaxf(peak, fmaxf(fabsf(L[i]), fabsf(R[i])));
  char path[512];
  snprintf(path, sizeof(path), "%s/%s.wav", outdir, file);
  WriteWav(path, L, R);
  printf("%-28s %5.0f s  peak %.1f dBFS\n", file, length, 20.0f * log10f(peak));
}

}  // namespace

int main(int argc, char** argv) {
  const char* out = argc > 1 ? argv[1] : ".";

  // 1-4: each pad alone in A, like the reference
  Render(out, "01_WARM_in_A", {{0, "WARM", A}, {50, nullptr, 0}}, 62);
  Render(out, "02_RING_in_A", {{0, "RING", A}, {50, nullptr, 0}}, 62);
  Render(out, "03_DEEP_in_A", {{0, "DEEP", A}, {50, nullptr, 0}}, 62);
  Render(out, "04_WIND_in_A", {{0, "WIND", A}, {50, nullptr, 0}}, 62);

  // 5: a typical set: song in G, transition into a song in D, then quiet prayer in D (DEEP)
  Render(out, "05_Lobpreis_Ablauf", {
    {0, "WARM", G},
    {45, "WARM", D},      // next song in D: crossfade
    {90, "DEEP", D},      // prayer: darker pad, same key
    {130, nullptr, 0},
  }, 145);

  // 6: same key, all four pads one after another
  Render(out, "06_Preset_Vergleich_in_E", {
    {0, "WARM", E}, {30, "RING", E}, {60, "WIND", E}, {90, "DEEP", E}, {120, nullptr, 0},
  }, 135);

  // 7: WARM through all twelve keys
  std::vector<Event> keys;
  int order[12] = {Cs, D, Ds, E, F, Fs, G, Gs, A, As, B, C};
  for (int i = 0; i < 12; i++) keys.push_back({i * 12.0f, "WARM", order[i]});
  keys.push_back({144, nullptr, 0});
  Render(out, "07_WARM_alle_Tonarten", keys, 158);

  // 8: key changes with big jumps, WARM then RING: the pads re-voice and stay in place
  std::vector<Event> jumps;
  int jump_keys[6] = {C, Cs, B, D, As, Ds};
  for (int i = 0; i < 6; i++) jumps.push_back({i * 15.0f, "WARM", jump_keys[i]});
  for (int i = 0; i < 6; i++) jumps.push_back({90 + i * 15.0f, "RING", jump_keys[i]});
  jumps.push_back({180, nullptr, 0});
  Render(out, "08_Tonartwechsel", jumps, 195);
  return 0;
}
