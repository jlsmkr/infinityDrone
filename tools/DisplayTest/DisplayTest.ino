// Display diagnosis for the Infinity Drone (Daisy Seed + 128x64 I2C OLED).
// Upload like the main sketch (DFU). Then watch the LED on the Daisy:
//
//   3x short                the sketch is running, the search starts
//   then ONE of these:
//   1x long  (1 s)          display found with the normal I2C hardware
//   2x long                 display found only with software I2C
//                           -> wiring is fine, the I2C driver of the board package is the problem
//   3x long                 display found with SDA and SCL swapped
//                           -> swap the two wires (SDA = D12, SCL = D11)
//   fast blinking, forever  display found nowhere -> power / wiring / broken display
//
// After 1x/2x/3x long the display cycles through three drivers, 4 s each, and
// shows the name of the driver that works ("SSD1309 NONAME2", "SSD1309 NONAME0", "SSD1306").
#include <Wire.h>
#include <U8g2lib.h>

#define SDA_PIN 12
#define SCL_PIN 11

uint8_t address = 0x3C;
int sda = SDA_PIN, scl = SCL_PIN;

void blink(int times, int on_ms, int off_ms) {
  for (int i = 0; i < times; i++) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(on_ms);
    digitalWrite(LED_BUILTIN, LOW);
    delay(off_ms);
  }
}

// ---- hardware I2C probe ----
bool hwFound(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

// ---- software I2C probe (open drain via pinMode, ~10 kHz) ----
void lineLow(int pin) { pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }
void lineRelease(int pin) { pinMode(pin, INPUT_PULLUP); }
void wait() { delayMicroseconds(50); }

bool swFound(int sda_pin, int scl_pin, uint8_t addr) {
  lineRelease(sda_pin); lineRelease(scl_pin); wait();
  // start
  lineLow(sda_pin); wait(); lineLow(scl_pin); wait();
  uint8_t b = addr << 1;  // write
  for (int i = 7; i >= 0; i--) {
    if (b & (1 << i)) lineRelease(sda_pin); else lineLow(sda_pin);
    wait(); lineRelease(scl_pin); wait(); lineLow(scl_pin); wait();
  }
  // ack bit: the display pulls SDA low
  lineRelease(sda_pin); wait(); lineRelease(scl_pin); wait();
  bool ack = digitalRead(sda_pin) == LOW;
  lineLow(scl_pin); wait();
  // stop
  lineLow(sda_pin); wait(); lineRelease(scl_pin); wait(); lineRelease(sda_pin); wait();
  return ack;
}

bool swSearch(int sda_pin, int scl_pin) {
  if (swFound(sda_pin, scl_pin, 0x3C)) { address = 0x3C; return true; }
  if (swFound(sda_pin, scl_pin, 0x3D)) { address = 0x3D; return true; }
  return false;
}

// ---- display test ----
bool use_sw = false;

void show(U8G2& d, const char* name) {
  d.setI2CAddress(address << 1);
  d.begin();
  d.clearBuffer();
  d.drawFrame(0, 0, 128, 64);
  d.setFont(u8g2_font_6x10_tr);
  d.drawStr(6, 14, use_sw ? "Display test (SW I2C)" : "Display test");
  d.drawStr(6, 34, name);
  char buf[24];
  snprintf(buf, sizeof(buf), "I2C address 0x%02X", address);
  d.drawStr(6, 54, buf);
  d.sendBuffer();
  delay(4000);
  d.clearDisplay();
}

U8G2* displays[3];
const char* names[3] = {"SSD1309 NONAME2", "SSD1309 NONAME0", "SSD1306"};

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  blink(3, 150, 150);
  delay(800);

  // 1. normal hardware I2C on the pins of the main sketch
  Wire.setSDA(SDA_PIN);
  Wire.setSCL(SCL_PIN);
  Wire.begin();
  if (hwFound(0x3C) || hwFound(0x3D)) {
    address = hwFound(0x3C) ? 0x3C : 0x3D;
    blink(1, 1000, 500);
  } else {
    Wire.end();
    // 2. software I2C on the same pins
    if (swSearch(SDA_PIN, SCL_PIN)) {
      use_sw = true;
      blink(2, 1000, 500);
    // 3. software I2C with SDA and SCL swapped
    } else if (swSearch(SCL_PIN, SDA_PIN)) {
      use_sw = true;
      sda = SCL_PIN; scl = SDA_PIN;
      blink(3, 1000, 500);
    } else {
      while (true) blink(1, 50, 50);  // nobody answers anywhere
    }
  }

  if (use_sw) {
    displays[0] = new U8G2_SSD1309_128X64_NONAME2_F_SW_I2C(U8G2_R0, scl, sda, U8X8_PIN_NONE);
    displays[1] = new U8G2_SSD1309_128X64_NONAME0_F_SW_I2C(U8G2_R0, scl, sda, U8X8_PIN_NONE);
    displays[2] = new U8G2_SSD1306_128X64_NONAME_F_SW_I2C(U8G2_R0, scl, sda, U8X8_PIN_NONE);
  } else {
    displays[0] = new U8G2_SSD1309_128X64_NONAME2_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE);
    displays[1] = new U8G2_SSD1309_128X64_NONAME0_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE);
    displays[2] = new U8G2_SSD1306_128X64_NONAME_F_HW_I2C(U8G2_R0, U8X8_PIN_NONE);
  }
}

void loop() {
  for (int i = 0; i < 3; i++) {
    displays[i]->setBusClock(use_sw ? 0 : 400000);
    show(*displays[i], names[i]);
  }
}
