#pragma once
// What the 128x64 display shows. Only draws into an Adafruit_GFX buffer and
// knows nothing about the Daisy, so it also compiles on a computer.
//
// Left:  the twelve keys like the hours of a clock, C at the top. A full dot is
//        the key that sounds, a ring the one Start will play.
// Right: the sound as a picture (it moves while the sound plays), below it a
//        bar that grows and shrinks with the fades.
//
// What is prepared and waits for Start lights up as a disc, right in its place.
#include <math.h>
#include "Adafruit_GFX.h"
#include "KeyGlyphs.h"
#include "Pictures.h"

struct ScreenState {
  int key;          // the key that sounds (also while it fades out):
                    // 0 = C ... 11 = B, -1 = silence
  int next_key;     // what Start will play
  Picture picture;  // of the sound that Start will play
  bool new_sound;   // Start will change the sound
  float level;      // 0 = silent ... 1 = faded in
  int phase;        // counts up to make the picture move
};

class Screen {
 public:
  explicit Screen(Adafruit_GFX& gfx) : g_(gfx) {}

  void Draw(const ScreenState& s) {
    bool sounding = s.key >= 0;
    bool new_key = sounding && s.key != s.next_key;
    g_.fillRect(0, 0, 128, 64, 0);

    for (int i = 0; i < 12; i++) Dot(i, 1.5f, 1);
    if (s.key != s.next_key) {
      Dot(s.next_key, 5.3f, 1);
      Dot(s.next_key, 3.2f, 0);
    }
    if (sounding) Dot(s.key, 5.3f, 1);
    if (new_key) Disc(32, 32, 19.6f, 1);
    DrawKey(s.next_key, 32, 32, new_key ? 0 : 1);

    if (sounding && s.new_sound) {
      Disc(97, 30, 28.4f, 1);
      DrawPicture(s.picture, 97, 30, 40, 2.0f, 0, 0);
    } else {
      DrawPicture(s.picture, 97, 30, 54, 2.6f, 1, sounding ? s.phase % 4 : 0);
    }
    if (sounding) g_.fillRect(68, 62, (int)(59 * s.level + 0.5f), 2, 1);
  }

 private:
  static constexpr float kTwoPi = 6.28318531f;

  void Disc(float cx, float cy, float r, int color) {
    for (int y = (int)floorf(cy - r); y <= cy + r; y++) {
      for (int x = (int)floorf(cx - r); x <= cx + r; x++) {
        if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r) g_.drawPixel(x, y, color);
      }
    }
  }
  // a dot at the hour of a key
  void Dot(int key, float r, int color) {
    float a = key * kTwoPi / 12.0f;
    Disc(32 + roundf(26.4f * sinf(a)), 32 - roundf(26.4f * cosf(a)), r, color);
  }

  // a key's name centred on (cx, cy); flat and sharp sit at the top
  void DrawKey(int key, int cx, int cy, int color) {
    // Spelled as on worship lead sheets: flats rather than sharps (except F#)
    static const char* const kNames[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    const char* name = kNames[key];
    const KeyGlyph& letter = FindGlyph(name[0]);
    int w = letter.w;
    if (name[1]) w += 2 + FindGlyph(name[1]).w;
    int x = cx - w / 2, y = cy - letter.h / 2;
    g_.drawBitmap(x, y, letter.bitmap, letter.w, letter.h, color);
    if (name[1]) {
      const KeyGlyph& sign = FindGlyph(name[1]);
      g_.drawBitmap(x + letter.w + 2, y, sign.bitmap, sign.w, sign.h, color);
    }
  }
  static const KeyGlyph& FindGlyph(char c) {
    int i = 0;
    while (i < 8 && kGlyphs[i].c != c) i++;
    return kGlyphs[i];
  }

  // A picture of about s x s pixels centred on (cx, cy), drawn with a round
  // pen of radius r. phase 0..3 are the steps of its movement.
  void DrawPicture(Picture picture, float cx, float cy, float s, float r, int color, int phase) {
    switch (picture) {
      case kSun:  // the rays turn
        Disc(cx, cy, s * 0.23f, color);
        for (int i = 0; i < 8; i++) {
          float a = kTwoPi * (i + phase / 4.0f) / 8.0f;
          for (int n = 0; n <= 8; n++) {
            float d = s * (0.34f + 0.11f * n / 8.0f);
            Disc(cx + d * cosf(a), cy + d * sinf(a), r, color);
          }
        }
        break;
      case kRings: {  // the rings breathe
        Disc(cx, cy, s * 0.09f, color);
        float inner = phase % 2 ? 0.24f : 0.27f, outer = phase % 2 ? 0.46f : 0.43f;
        for (int n = 0; n <= 160; n++) {
          float x = s * cosf(kTwoPi * n / 160.0f), y = s * sinf(kTwoPi * n / 160.0f);
          Disc(cx + inner * x, cy + inner * y, r - 0.4f, color);
          Disc(cx + outer * x, cy + outer * y, r - 0.4f, color);
        }
        break;
      }
      case kWaves:  // the waves roll
        for (int i = -1; i <= 1; i++) {
          for (int n = 0; n <= 120; n++) {
            float t = n / 120.0f;
            Disc(cx + s * (t - 0.5f) * 0.94f,
                 cy + s * 0.3f * i + s * 0.075f * sinf(kTwoPi * (2.0f * t + phase / 4.0f)), r, color);
          }
        }
        break;
      case kWind: {  // the gusts blow to and fro
        float shift = phase % 2 ? s * 0.04f : 0.0f;
        Gust(cx, cy - 0.08f * s, s, 0.50f, 0.14f, 1, shift, r - 0.2f, color);
        Gust(cx, cy + 0.10f * s, s, 0.76f, 0.13f, 1, shift, r - 0.2f, color);
        Gust(cx, cy + 0.27f * s, s, 0.52f, 0.10f, -1, shift, r - 0.2f, color);
        break;
      }
    }
  }
  // a line that curls up (up = 1) or down (-1) at its end
  void Gust(float cx, float y, float s, float length, float curl, int up, float shift, float r, int color) {
    float x0 = cx - s * 0.47f, x1 = x0 + length * s + shift, q = curl * s;
    for (int n = 0; n <= 60; n++) Disc(x0 + (x1 - x0) * n / 60.0f, y, r, color);
    for (int n = 0; n <= 50; n++) {
      float a = kTwoPi * (0.25f - 0.68f * n / 50.0f);
      Disc(x1 + q * cosf(a), y - up * q + up * q * sinf(a), r, color);
    }
  }

  Adafruit_GFX& g_;
};
