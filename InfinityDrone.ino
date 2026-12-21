#include "DaisyDuino.h"
#include "Wire.h"
#include "Adafruit_GFX.h"
#include "Adafruit_SSD1306.h"
#include "Engine.h"
#include "Presets.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

// 1: print the audio CPU load to the serial monitor every 2 s (115200 baud)
#define SHOW_CPU_LOAD 1

#define SDA_PIN 12
#define SCL_PIN 11

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const PadPreset* current_config = &PRESETS[0];
const PadPreset* next_config = &PRESETS[0];

float sr;
int next_midi = 69, current_midi = 69;
bool is_stopped = true;   // Stop was pressed (or nothing played yet)
bool is_fading = false;   // stopped, but the pad is still fading out
int active_pad = 0;
// Spelled as on worship lead sheets: flats rather than sharps (except F#)
const char* NOTE_NAMES[] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

static Engine engine;                          // small, fast state in internal RAM
static ReverbMemory reverb_memory DSY_SDRAM_BSS;  // ~400 KB of delay lines in SDRAM

Switch start_button, stop_button, set_button, prev_button, next_button;

volatile float cpu_load = 0.0f, cpu_peak = 0.0f;

void AudioCallback(float **in, float **out, size_t size) {
#if SHOW_CPU_LOAD
  uint32_t start = DWT->CYCCNT;
#endif
  engine.Process(out[0], out[1], size);
#if SHOW_CPU_LOAD
  // share of the time available for this block (480 MHz core clock)
  float load = (float)(DWT->CYCCNT - start) / ((float)size * (480000000.0f / sr));
  cpu_load += (load - cpu_load) * 0.01f;
  if (load > cpu_peak) cpu_peak = load;
#endif
}

// draws text centred in the box (x, y, w, h)
void drawCentered(const char* text, int size, int x, int y, int w, int h) {
  int16_t x1, y1;
  uint16_t tw, th;
  display.setTextSize(size);
  display.getTextBounds(text, 0, 0, &x1, &y1, &tw, &th);
  display.setCursor(x + (w - (int)tw) / 2, y + (h - (int)th) / 2);
  display.print(text);
}

// Left half: what is sounding now. Right half: what Start will play next.
// The right half is inverted while it differs from what is playing, i.e.
// while a change is prepared and waits for Start.
void drawUi() {
  const int mid_x = 64;
  const int split_y = 21;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // left: playing pad and key; while fading out "..." instead of the name
  if (!is_stopped) {
    drawCentered(current_config->name, 2, 0, 0, mid_x, split_y);
    drawCentered(NOTE_NAMES[current_midi % 12], 3, 0, split_y, mid_x, SCREEN_HEIGHT - split_y);
  } else if (is_fading) {
    drawCentered("...", 2, 0, 0, mid_x, split_y);
    drawCentered(NOTE_NAMES[current_midi % 12], 3, 0, split_y, mid_x, SCREEN_HEIGHT - split_y);
  }

  // right: the prepared pad and key
  bool pending = is_stopped || next_config != current_config || next_midi != current_midi;
  if (pending) {
    display.fillRect(mid_x, 0, SCREEN_WIDTH - mid_x, SCREEN_HEIGHT, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
  }
  drawCentered(next_config->name, 2, mid_x, 0, SCREEN_WIDTH - mid_x, split_y);
  drawCentered(NOTE_NAMES[next_midi % 12], 3, mid_x, split_y, SCREEN_WIDTH - mid_x, SCREEN_HEIGHT - split_y);
  display.setTextColor(SSD1306_WHITE);

  display.display();
}

void SwitchPad() {
  // already playing exactly this: nothing to do (a double tap must not restart the fade-in)
  if (!is_stopped && next_config == current_config && next_midi == current_midi) return;
  // the engine crossfades from whatever is playing into the new pad/key
  engine.Play(next_config, next_midi);
  current_config = next_config;
  current_midi = next_midi;
  is_stopped = false;
  is_fading = false;
  drawUi();
}

void setup() {
  // LED on the Daisy: solid while starting up, slow blink once running.
  // If it stays on, the sketch got stuck in setup().
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);

  // init buttons
  start_button.Init(1000, true, 15, INPUT_PULLUP);
  stop_button.Init(1000, true, 16, INPUT_PULLUP);
  set_button.Init(1000, true, 17, INPUT_PULLUP);
  prev_button.Init(1000, true, 18, INPUT_PULLUP);
  next_button.Init(1000, true, 19, INPUT_PULLUP);

  // init display
  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    while (true); 
  }

  // init daisy
  DAISY.init(DAISY_SEED, AUDIO_SR_48K);
  sr = DAISY.get_samplerate();

  engine.Init(sr, &reverb_memory);

#if SHOW_CPU_LOAD
  Serial.begin(115200);
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;  // enable the cycle counter
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
#endif

  drawUi();

  DAISY.begin(AudioCallback);
}

void loop() {
  // debounce all buttons
  start_button.Debounce();
  stop_button.Debounce();
  set_button.Debounce();
  prev_button.Debounce();
  next_button.Debounce();

  // handle button press
  bool do_ui_change = false;

  if (start_button.RisingEdge()) {
    SwitchPad();
  }
  if (stop_button.RisingEdge() && !is_stopped) {
    // fade everything out (the release of the pad, then the reverb tail)
    engine.Stop();
    is_stopped = true;
    is_fading = true;
    drawUi();
  }
  // Set: next pad
  if (set_button.RisingEdge()) {
    active_pad = (active_pad + 1) % PRESET_COUNT;
    next_config = &PRESETS[active_pad];
    do_ui_change = true;
  }
  // Prev / Next: key down / up, C#4 ... C5
  if (prev_button.RisingEdge()) {
    next_midi = next_midi > 61 ? next_midi - 1 : 72;
    do_ui_change = true;
  }
  if (next_button.RisingEdge()) {
    next_midi = next_midi < 72 ? next_midi + 1 : 61;
    do_ui_change = true;
  }

  // after Stop: clear the left half once the pad has faded out
  if (is_fading && !engine.Sounding()) {
    is_fading = false;
    do_ui_change = true;
  }

  if (do_ui_change) {
    drawUi();
  }

#if SHOW_CPU_LOAD
  static uint32_t last_print = 0;
  if (millis() - last_print > 2000) {
    last_print = millis();
    Serial.print("CPU ");
    Serial.print(cpu_load * 100.0f, 1);
    Serial.print(" %  (peak ");
    Serial.print(cpu_peak * 100.0f, 1);
    Serial.println(" %)");
    cpu_peak = 0.0f;
  }
#endif

  // heartbeat: the sketch is alive
  digitalWrite(LED_BUILTIN, (millis() / 500) % 2);

  delay(5);
}