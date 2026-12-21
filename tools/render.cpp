// Offline renderer: hear the pad on your computer without the Daisy.
//   clang++ -std=c++20 -O2 -I.. render.cpp ../Presets.cpp -o render && ./render [outdir] [preset]
// Writes one WAV per preset (A, D, E, then stop) into outdir.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <vector>
#include "Engine.h"
#include "Presets.h"

static void writeWav(const char* path, const std::vector<float>& l, const std::vector<float>& r, int sr) {
  FILE* f = fopen(path, "wb");
  uint32_t n = (uint32_t)l.size(), data = n * 2 * 2, riff = 36 + data, sr32 = sr, br = sr * 4, fmt = 16;
  uint16_t pcm = 1, ch = 2, ba = 4, bits = 16;
  fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
  fwrite(&fmt, 4, 1, f); fwrite(&pcm, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr32, 4, 1, f);
  fwrite(&br, 4, 1, f); fwrite(&ba, 2, 1, f); fwrite(&bits, 2, 1, f);
  fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
  for (uint32_t i = 0; i < n; i++) {
    int16_t s[2] = {(int16_t)(dsp::clampf(l[i], -1, 1) * 32767), (int16_t)(dsp::clampf(r[i], -1, 1) * 32767)};
    fwrite(s, 2, 2, f);
  }
  fclose(f);
}

int main(int argc, char** argv) {
  const int sr = 48000, block = 48;
  const char* outdir = argc > 1 ? argv[1] : ".";
  const char* only = argc > 2 ? argv[2] : nullptr;
  static Engine engine;
  static ReverbMemory memory;
  for (int p = 0; p < PRESET_COUNT; p++) {
    if (only && strcmp(only, PRESETS[p].name) != 0) continue;
    engine.Init(sr, &memory);
    // A for 30 s, D for 25 s, E for 25 s, then stop and let it ring 15 s
    struct { float t; int midi; } events[] = {{0, 69}, {30, 62}, {55, 64}, {80, -1}};
    float total = 95.0f;
    size_t n = (size_t)(total * sr);
    std::vector<float> L(n), R(n);
    int ev = 0;
    double peak = 0, rms = 0;
    auto t0 = std::chrono::steady_clock::now();
    for (size_t i = 0; i < n; i += block) {
      float t = (float)i / sr;
      while (ev < 4 && t >= events[ev].t) {
        if (events[ev].midi < 0) engine.Stop(); else engine.Play(&PRESETS[p], events[ev].midi);
        ev++;
      }
      size_t len = std::min((size_t)block, n - i);
      engine.Process(&L[i], &R[i], len);
    }
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    size_t cnt = 0;
    for (size_t i = 10 * sr; i < (size_t)(80 * sr); i++) {
      peak = std::max(peak, (double)std::max(fabsf(L[i]), fabsf(R[i])));
      rms += L[i] * L[i] + R[i] * R[i]; cnt += 2;
    }
    rms = sqrt(rms / cnt);
    double tail = 0;
    for (size_t i = 93 * sr; i < n; i++) tail = std::max(tail, (double)fabsf(L[i]));
    char path[512];
    snprintf(path, sizeof(path), "%s/pad_%s.wav", outdir, PRESETS[p].name);
    writeWav(path, L, R, sr);
    printf("%-5s peak %.2f (%.1f dBFS)  rms %.1f dBFS  tail@93s %.4f  render %.2fx realtime\n",
           PRESETS[p].name, peak, 20 * log10(peak), 20 * log10(rms), tail, total / secs);
  }
}
