#pragma once
// What the 128x64 display shows. Only draws into an Adafruit_GFX buffer and
// knows nothing about the Daisy, so it also compiles on a computer.
//
//   nothing prepared:  key big, name of the sound, fade bar | keyboard
//   change prepared:   playing key and sound > next key and sound (inverted) | keyboard
//
// On the keyboard the sounding key is solid, the prepared one chequered.
#include <string.h>
#include "Adafruit_GFX.h"
#include "Fonts/FreeSansBold9pt7b.h"
#include "KeyGlyphs.h"

struct ScreenState {
  const char* sound;       // what sounds now (also while it fades out);
  int key;                 // key 0 = C ... 11 = B, -1 = nothing sounds
  const char* next_sound;  // what Start will play
  int next_key;
  float bar;               // 0..1: progress of a fade, below 0 = no bar
};

class Screen {
 public:
  explicit Screen(Adafruit_GFX& gfx) : g_(gfx) {}

  void Draw(const ScreenState& s) {
    g_.fillRect(0, 0, 128, 64, 0);
    DrawKeyboard(s);
    bool new_sound = s.sound != s.next_sound;
    if (s.key >= 0 && (new_sound || s.key != s.next_key)) {
      DrawKey(s.key, kSmallGlyphs, 2, 20, 13, 1);
      DrawSmall(s.sound, 20, 29);
      if (s.bar >= 0.0f) g_.fillRect(0, 40, (int)(46 * s.bar), 2, 1);
      // inverted: prepared, waits for Start
      g_.fillRect(48, 0, 80, 42, 1);
      for (int i = -5; i <= 5; i++) g_.drawFastHLine(48, 20 + i, 6 - (i < 0 ? -i : i), 0);
      if (new_sound) {
        DrawKey(s.next_key, kSmallGlyphs, 2, 90, 13, 0);
        DrawName(s.next_sound, 90, 34, 0);
      } else {
        DrawKey(s.next_key, kBigGlyphs, 3, 90, 21, 0);
      }
    } else {
      DrawKey(s.next_key, kBigGlyphs, 3, 24, 20, 1);
      DrawName(s.next_sound, 92, 14, 1);
      if (s.key < 0) DrawSmall("STOP", 93, 28);
      if (s.bar >= 0.0f) g_.fillRect(63, 30, (int)(58 * s.bar), 3, 1);
    }
  }

 private:
  static const int kTop = 45, kBottom = 63;  // of the keyboard

  // a key's name centred on (cx, cy); flat and sharp sit at the top
  void DrawKey(int key, const KeyGlyph* glyphs, int gap, int cx, int cy, int color) {
    // Spelled as on worship lead sheets: flats rather than sharps (except F#)
    static const char* const kNames[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    const char* name = kNames[key];
    const KeyGlyph& letter = Find(glyphs, name[0]);
    int w = letter.w;
    if (name[1]) w += gap + Find(glyphs, name[1]).w;
    int x = cx - w / 2, y = cy - letter.h / 2;
    g_.drawBitmap(x, y, letter.bitmap, letter.w, letter.h, color);
    if (name[1]) {
      const KeyGlyph& sign = Find(glyphs, name[1]);
      g_.drawBitmap(x + letter.w + gap, y, sign.bitmap, sign.w, sign.h, color);
    }
  }
  static const KeyGlyph& Find(const KeyGlyph* glyphs, char c) {
    int i = 0;
    while (i < 8 && glyphs[i].c != c) i++;
    return glyphs[i];
  }

  // a sound's name, bold, centred on (cx, cy)
  void DrawName(const char* text, int cx, int cy, int color) {
    int16_t x, y;
    uint16_t w, h;
    g_.setFont(&FreeSansBold9pt7b);
    g_.setTextSize(1);
    g_.setTextColor(color);
    g_.getTextBounds(text, 0, 0, &x, &y, &w, &h);
    g_.setCursor(cx - w / 2 - x, cy - h / 2 - y);
    g_.print(text);
  }

  // small text (5x7 pixels per letter), centred on cx, top at y
  void DrawSmall(const char* text, int cx, int y) {
    g_.setFont(nullptr);
    g_.setTextSize(1);
    g_.setTextColor(1);
    g_.setCursor(cx - (int)strlen(text) * 3, y);
    g_.print(text);
  }

  // one octave, C to B; white keys are 18 pixels wide, black keys 11
  void DrawKeyboard(const ScreenState& s) {
    static const int kWhite[7] = {0, 2, 4, 5, 7, 9, 11};
    static const int kBlack[5] = {1, 3, 6, 8, 10};
    static const int kBlackEdge[5] = {1, 2, 4, 5, 6};  // the line between white keys it sits on
    const int height = kBottom - kTop + 1;
    g_.drawFastHLine(1, kBottom, 127, 1);
    for (int i = 0; i <= 7; i++) g_.drawFastVLine(1 + i * 18, kTop, height, 1);
    for (int i = 0; i < 7; i++) Mark(s, kWhite[i], 3 + i * 18, kTop + 2, 15, height - 4);
    for (int i = 0; i < 5; i++) {
      int x = kBlackEdge[i] * 18 - 4;
      g_.fillRect(x - 1, kTop, 13, 13, 0);
      g_.drawRect(x, kTop, 11, 12, 1);
      Mark(s, kBlack[i], x + 1, kTop + 1, 9, 10);
    }
    g_.drawFastHLine(1, kTop, 127, 1);
  }
  void Mark(const ScreenState& s, int key, int x, int y, int w, int h) {
    if (key == s.key) {
      g_.fillRect(x, y, w, h, 1);
    } else if (key == s.next_key) {
      for (int j = y; j < y + h; j++) {
        for (int i = x; i < x + w; i++) {
          if ((i + j) % 2 == 0) g_.drawPixel(i, j, 1);
        }
      }
    }
  }

  Adafruit_GFX& g_;
};
