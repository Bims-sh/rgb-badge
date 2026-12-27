// How the owner wants the badge to look: colours, the name badge's scenes and what a meeting shows.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "core/meet.h"

constexpr int LOOK_SCENES = 8, LOOK_TEXT_MAX = 27, LOOK_ART_MAX = 9;
constexpr int LOOK_THEMES = 5, LOOK_OWN_THEME = 5;  // the kaomoji's own themes come first
constexpr int LOOK_HOLD_MAX_S = 60;
constexpr uint8_t LOOK_VERSION = 1;  // a new layout needs a new number: older stored looks are dropped

struct LookScene {
  uint8_t on;
  char art[LOOK_ART_MAX + 1];    // a built-in scene by its name, or empty for the text
  char text[LOOK_TEXT_MAX + 1];
};

struct BadgeLook {
  uint8_t version;
  uint8_t name_rgb[3];
  uint8_t hold_s;                // seconds per scene, 0: each scene's own
  uint8_t theme;                 // the kaomoji's, LOOK_OWN_THEME for the two colours below
  uint8_t face_rgb[3], extras_rgb[3];
  uint8_t hello, five;           // greet those who come and go; answer a high five
  uint8_t chosen;                // the scenes below count; else all built-in ones are shown
  uint8_t scene_n;
  LookScene scenes[LOOK_SCENES];
};
constexpr BadgeLook BADGE_DEFAULT_LOOK = {LOOK_VERSION, {0x75, 0xB5, 0x4B}, 0, 0, {0x75, 0xB5, 0x4B}, {0xEB, 0x5D, 0x9D}, 1, 1, 0, 0, {}};

// Capitals, and only what both fonts can show; no spaces at the ends. Returns the length.
inline int look_clean_text(char *out, int max, const char *in, size_t n) {
  int have = 0;
  for (size_t i = 0; i < n && in[i] && have < max; i++) {
    char c = in[i] >= 'a' && in[i] <= 'z' ? (char)(in[i] - 'a' + 'A') : in[i];
    if (c == ' ' ? have > 0 : name_glyph(c) != nullptr) out[have++] = c;
  }
  while (have && out[have - 1] == ' ') have--;
  out[have] = 0;
  return have;
}

// Puts right what the store or the page may have got wrong.
inline void look_check(BadgeLook &l) {
  if (l.version != LOOK_VERSION) l = BADGE_DEFAULT_LOOK;
  if (l.hold_s > LOOK_HOLD_MAX_S) l.hold_s = LOOK_HOLD_MAX_S;
  if (l.theme > LOOK_OWN_THEME) l.theme = 0;
  if (l.scene_n > LOOK_SCENES) l.scene_n = LOOK_SCENES;
  l.hello = l.hello != 0, l.five = l.five != 0, l.chosen = l.chosen != 0;
  for (LookScene &s : l.scenes) {
    s.on = s.on != 0;
    s.art[LOOK_ART_MAX] = s.text[LOOK_TEXT_MAX] = 0;
  }
}

// A screen's colour as LED levels in sixteenths, white at LOOK_WHITE. A colour too dark to be
// seen on the LEDs is made brighter.
constexpr float LOOK_GAMMA = 1.6f, LOOK_WHITE = 208, LOOK_FAINTEST = 48;
inline void look_sixteenths(const uint8_t rgb[3], uint8_t out[3]) {
  float level[3], most = 0;
  for (int c = 0; c < 3; c++) level[c] = LOOK_WHITE * powf(rgb[c] / 255.0f, LOOK_GAMMA), most = fmaxf(most, level[c]);
  for (int c = 0; c < 3; c++) {
    float v = most <= 0 ? LOOK_FAINTEST : most < LOOK_FAINTEST ? level[c] * LOOK_FAINTEST / most : level[c];
    out[c] = (uint8_t)(v + 0.5f);
  }
}
