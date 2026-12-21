#include "DaisyDuino.h"
#include "Wire.h"
#include "Adafruit_GFX.h"
#include "Adafruit_SSD1306.h"
#include "Engine.h"
#include "Presets.h"
#include <new>

// Shown on the display at start-up. Raise it with every release.
#define FIRMWARE_VERSION "1.2.0"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

// 1: show the audio CPU load (peak of the last 2 s) small in the bottom left
// corner of the display and print it to the serial port (115200 baud)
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

// The engine (all pads and the reverb's small state, ~50 KB) lives in DTCM:
// 128 KB of zero-wait RAM next to the core that the linker script leaves
// unused. In normal RAM it sits behind a 16 KB data cache, which the reverb
// keeps filling with SDRAM data, so with big pads most accesses missed and a
// crossfade overloaded the CPU. The sine table takes the first 64 KB (DSP.h).
static_assert(sizeof(float) * (dsp::kSineSize + 1) <= 0x10400, "the sine table overlaps the engine");
static Engine& engine = *reinterpret_cast<Engine*>(0x20010400u);
static_assert(sizeof(Engine) <= 0x20000 - 0x10400 - 16, "the engine does not fit into DTCM");
// The reverb's 400 KB of delay lines live in the internal AXI RAM, which
// became free when the engine moved to DTCM: much faster than the external
// SDRAM, where every cache miss costs many cycles.
static ReverbMemory reverb_memory;

// ---- Update mode ----
// Holding STOP and START while switching on starts the STM32's built-in USB
// bootloader (DFU), the same thing BOOT + RESET do: the pedal can then be
// updated over USB without opening it. The sketch can't jump there directly
// (clocks, caches and interrupts are already set up), so it leaves a note at
// the end of DTCM, which survives a reset but is never touched by the linker,
// and resets. Right after the reset, before the Arduino core sets anything
// up, EnterBootloaderIfAsked() finds the note and jumps into the bootloader.
// The bootloader lives in ROM and can't be overwritten: a failed update can
// always be repeated.
static volatile uint32_t* const boot_note = reinterpret_cast<volatile uint32_t*>(0x2001FFF0u);
static const uint32_t kBootMagic = 0xB007DF00u;
static const uint32_t kSystemBootloader = 0x1FF09800u;  // STM32H750 system memory

static void EnterBootloaderIfAsked() {
  if (boot_note[0] != kBootMagic || boot_note[1] != ~kBootMagic) return;
  boot_note[0] = 0;
  boot_note[1] = 0;
  __disable_irq();
  SysTick->CTRL = 0;
  for (int i = 0; i < 8; i++) {
    NVIC->ICER[i] = 0xFFFFFFFFu;
    NVIC->ICPR[i] = 0xFFFFFFFFu;
  }
  __enable_irq();
  const uint32_t* vectors = reinterpret_cast<const uint32_t*>(kSystemBootloader);
  __set_MSP(vectors[0]);
  reinterpret_cast<void (*)(void)>(vectors[1])();
  while (true) {}
}
// .preinit_array runs before all constructors, so before the Arduino core's
// start-up (premain) turns on caches, clocks and the SysTick.
__attribute__((section(".preinit_array"), used))
static void (*const enter_bootloader_if_asked)(void) = EnterBootloaderIfAsked;

void StartUpdateMode() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(28, 2);
  display.print("UPDATE");
  display.setTextSize(1);
  display.setCursor(0, 26);
  display.print("Connect USB and open");
  display.setCursor(0, 37);
  display.print("flash.daisy.audio");
  display.setCursor(0, 54);
  display.print("now v" FIRMWARE_VERSION);
  display.display();
  boot_note[0] = kBootMagic;
  boot_note[1] = ~kBootMagic;
  __DSB();
  NVIC_SystemReset();
}

Switch start_button, stop_button, set_button, prev_button, next_button;

volatile float cpu_load = 0.0f, cpu_peak = 0.0f;
float shown_cpu_peak = 0.0f;  // what the display shows

void AudioCallback(float **in, float **out, size_t size) {
#if SHOW_CPU_LOAD
  uint32_t start = DWT->CYCCNT;
#endif
  engine.Process(out[0], out[1], size);
#if SHOW_CPU_LOAD
  // share of the time available for this block
  float load = (float)(DWT->CYCCNT - start) / ((float)size * ((float)SystemCoreClock / sr));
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

#if SHOW_CPU_LOAD
  display.setTextSize(1);
  display.setCursor(0, 56);
  display.print((int)(shown_cpu_peak * 100.0f + 0.5f));
  display.print("%");
#endif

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

// Run the core at 480 MHz instead of the 400 MHz the Arduino core picks for
// the Daisy Seed (480 MHz is libDaisy's default). Same as the core's own
// SystemClock_Config, only PLL1 N = 240 and 4 flash wait states; audio
// (PLL3), SDRAM (PLL2) and the buses stay as they were.
extern "C" void SystemClock_Config(void) {
  RCC_OscInitTypeDef RCC_OscInitStruct = {};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {};
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {};

  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);
  while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}
  __HAL_RCC_PLL_PLLSOURCE_CONFIG(RCC_PLLSOURCE_HSE);
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48 | RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 4;
  RCC_OscInitStruct.PLL.PLLN = 240;  // 480 MHz
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 5;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1VCIRANGE_2;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1VCOWIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) Error_Handler();
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 |
                                RCC_CLOCKTYPE_PCLK2 | RCC_CLOCKTYPE_D3PCLK1 | RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK) Error_Handler();
  PeriphClkInitStruct.PeriphClockSelection =
    RCC_PERIPHCLK_USART1 | RCC_PERIPHCLK_RNG | RCC_PERIPHCLK_SPI1 | RCC_PERIPHCLK_SAI2 |
    RCC_PERIPHCLK_SAI1 | RCC_PERIPHCLK_SDMMC | RCC_PERIPHCLK_I2C2 | RCC_PERIPHCLK_ADC |
    RCC_PERIPHCLK_I2C1 | RCC_PERIPHCLK_USB | RCC_PERIPHCLK_QSPI | RCC_PERIPHCLK_FMC;
  PeriphClkInitStruct.PLL2.PLL2M = 4;
  PeriphClkInitStruct.PLL2.PLL2N = 100;
  PeriphClkInitStruct.PLL2.PLL2P = 8;
  PeriphClkInitStruct.PLL2.PLL2Q = 10;
  PeriphClkInitStruct.PLL2.PLL2R = 2;
  PeriphClkInitStruct.PLL2.PLL2RGE = RCC_PLL2VCIRANGE_2;
  PeriphClkInitStruct.PLL2.PLL2VCOSEL = RCC_PLL2VCOWIDE;
  PeriphClkInitStruct.PLL2.PLL2FRACN = 0;
  PeriphClkInitStruct.PLL3.PLL3M = 6;
  PeriphClkInitStruct.PLL3.PLL3N = 295;
  PeriphClkInitStruct.PLL3.PLL3P = 64;
  PeriphClkInitStruct.PLL3.PLL3Q = 4;
  PeriphClkInitStruct.PLL3.PLL3R = 32;
  PeriphClkInitStruct.PLL3.PLL3RGE = RCC_PLL3VCIRANGE_1;
  PeriphClkInitStruct.PLL3.PLL3VCOSEL = RCC_PLL3VCOWIDE;
  PeriphClkInitStruct.PLL3.PLL3FRACN = 0;
  PeriphClkInitStruct.FmcClockSelection = RCC_FMCCLKSOURCE_PLL2;
  PeriphClkInitStruct.QspiClockSelection = RCC_QSPICLKSOURCE_D1HCLK;
  PeriphClkInitStruct.SdmmcClockSelection = RCC_SDMMCCLKSOURCE_PLL;
  PeriphClkInitStruct.Sai1ClockSelection = RCC_SAI1CLKSOURCE_PLL3;
  PeriphClkInitStruct.Sai23ClockSelection = RCC_SAI23CLKSOURCE_PLL3;
  PeriphClkInitStruct.Spi123ClockSelection = RCC_SPI123CLKSOURCE_PLL2;
  PeriphClkInitStruct.Usart234578ClockSelection = RCC_USART234578CLKSOURCE_D2PCLK1;
  PeriphClkInitStruct.Usart16ClockSelection = RCC_USART16CLKSOURCE_D2PCLK2;
  PeriphClkInitStruct.I2c123ClockSelection = RCC_I2C123CLKSOURCE_D2PCLK1;
  PeriphClkInitStruct.I2c4ClockSelection = RCC_I2C4CLKSOURCE_PLL3;
  PeriphClkInitStruct.UsbClockSelection = RCC_USBCLKSOURCE_HSI48;
  PeriphClkInitStruct.AdcClockSelection = RCC_ADCCLKSOURCE_PLL3;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK) Error_Handler();
  HAL_PWREx_EnableUSBVoltageDetector();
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

  // STOP + START held while switching on: update mode
  delay(20);  // let the pull-ups settle
  if (digitalRead(15) == LOW && digitalRead(16) == LOW) StartUpdateMode();

  // start-up screen with the version
  uint32_t splash_start = millis();
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(22, 18);
  display.print("INFINITY DRONE");
  display.setCursor(46, 36);
  display.print("v" FIRMWARE_VERSION);
  display.display();

  // DTCM is not cleared at boot like normal RAM: start from zeros
  memset(&engine, 0, sizeof(Engine));
  new (&engine) Engine();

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

  while (millis() - splash_start < 1500) {}  // show the version for a moment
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
    shown_cpu_peak = cpu_peak;
    cpu_peak = 0.0f;
    drawUi();
  }
#endif

  // heartbeat: the sketch is alive
  digitalWrite(LED_BUILTIN, (millis() / 500) % 2);

  delay(5);
}