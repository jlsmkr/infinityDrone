// The pedal's sound engine as a WebAssembly module: the same Engine.h and
// Presets.cpp as on the Daisy, with a few plain C functions around them.
#include "../../../Engine.h"
#include "../../../Presets.h"

#define EXPORT(name) extern "C" __attribute__((export_name(#name)))

static Engine engine;
static ReverbMemory reverb_memory;
static float out_l[MAX_BLOCK], out_r[MAX_BLOCK];

EXPORT(init) void init(float sample_rate) { engine.Init(sample_rate, &reverb_memory); }
EXPORT(play) void play(int preset, int midi) {
  if (preset >= 0 && preset < PRESET_COUNT) engine.Play(&PRESETS[preset], midi);
}
EXPORT(stop) void stop() { engine.Stop(); }
EXPORT(sounding) int sounding() { return engine.Sounding(); }
EXPORT(process) void process(int n) { engine.Process(out_l, out_r, n > MAX_BLOCK ? MAX_BLOCK : n); }
EXPORT(left) float* left() { return out_l; }
EXPORT(right) float* right() { return out_r; }
EXPORT(preset_count) int preset_count() { return PRESET_COUNT; }
EXPORT(preset_name) const char* preset_name(int i) { return PRESETS[i].name; }
