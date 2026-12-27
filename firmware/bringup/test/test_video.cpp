// g++ -std=c++17 -O2 -Wall -Wextra -Isrc -o /tmp/test_video test/test_video.cpp && /tmp/test_video
// The videos from the card (src/effects/video.h, sd/): the decoder on a made-up video, damaged files, then
// Bad Apple and the Doom demo as the apps play them: every frame decodes to
// the byte its keyframe says, seeking lands on the picture playing gets, the
// clock runs at the video's rate, the buttons pause and skip (to keyframes),
// and the picture is the palette at the LIGHT setting, never above
// LED_MAX_LEVEL.
#include <assert.h>
#include <stdio.h>
#include <vector>
#include "card.h"
#include "apps/app_badapple.h"
#include "apps/app_crysis.h"
#include "apps/app_doomdemo.h"

static BadgeGrb grb;

static BadgeFrame frame_of(float dt, uint8_t pressed = 0, float light = 1) {
  static uint16_t best;
  BadgeFrame f = {};
  f.dt = dt, f.acc[1] = 1, f.pressed = pressed, f.held = pressed, f.light = light, f.best = &best;
  return f;
}

static int max_level() {
  int most = 0;
  for (auto &lane : grb)
    for (uint8_t v : lane) most = v > most ? v : most;
  return most;
}

// Plays on for `calls` frames of dt seconds, the buttons `pressed` in the first.
static void play(VideoApp &a, const Video &v, int calls, float dt, uint8_t pressed = 0, float light = 1) {
  for (int i = 0; i < calls; i++) {
    BadgeFrame f = frame_of(dt, i ? 0 : pressed, light);
    video_app_frame(a, v, f, grb);
  }
}

// Returns the brightest level in the palette.
static int check_video(const Video &v) {
  // The palette is in LED levels and small enough for the codes.
  assert(v.colours >= 2 && v.colours <= 128 && v.frames > v.key && v.fps > 0);
  int brightest = 0;
  for (int c = 0; c < v.colours; c++)
    for (int i = 0; i < 3; i++) brightest = v.palette[c][i] > brightest ? v.palette[c][i] : brightest;
  // Played through, every keyframe starts where the table says, and the data ends with the last frame.
  static VideoApp a, b;
  memset(&a, 0, sizeof a);
  std::vector<std::vector<uint8_t>> seen;
  for (int n = 0; n < v.frames; n++) {
    if (n % v.key == 0) assert(a.at == v.keys[n / v.key]);
    video_next(a, v);
    if (n % (7 * v.key) == 0) seen.emplace_back(a.pix, a.pix + VIDEO_N);
  }
  assert(a.at == v.bytes && a.next == v.frames);
  // Seeking anywhere lands on the keyframe at or before it, with the picture playing gave.
  for (int n = 0, k = 0; n < v.frames; n += 7 * v.key, k++) {
    memset(&b, 0, sizeof b);
    video_seek(b, v, n + v.key - 1 < v.frames ? n + v.key - 1 : n);
    assert(video_now(b) == n && !memcmp(b.pix, seen[k].data(), VIDEO_N));
  }
  return brightest;
}

static void check_app(const Video &v) {
  static VideoApp a;
  memset(&a, 0, sizeof a);
  // The zeroed state shows the first frame; a second at 60 frames a second or at 20 is fps frames on.
  play(a, v, 1, 1 / 60.0f);
  assert(video_now(a) == 0);
  play(a, v, 60, 1 / 60.0f);
  assert(abs(video_now(a) - v.fps) <= 1);
  play(a, v, 20, 1 / 20.0f);
  assert(abs(video_now(a) - 2 * v.fps) <= 1);
  // The middle button pauses and goes on.
  int at = video_now(a);
  play(a, v, 90, 1 / 60.0f, BADGE_MIDDLE);
  assert(a.paused && video_now(a) == at);
  play(a, v, 30, 1 / 60.0f, BADGE_MIDDLE);
  assert(!a.paused && abs(video_now(a) - at - v.fps / 2) <= 1);
  // Bottom skips 10 s on, top 10 s back, to the keyframe at or before; never before the start.
  at = video_now(a) + 10 * v.fps;
  play(a, v, 1, 0.005f, BADGE_BOTTOM);
  assert(video_now(a) == at - at % v.key);
  play(a, v, 1, 0.005f, BADGE_TOP);
  play(a, v, 1, 0.005f, BADGE_TOP);
  assert(video_now(a) == 0);
  // At the end it starts again.
  video_seek(a, v, v.frames - 1);
  play(a, v, (int)((v.frames - video_now(a)) * 60.0f / v.fps) + 30, 1 / 60.0f);
  assert(video_now(a) < v.fps);
  // Skipping past the end goes round too.
  video_seek(a, v, v.frames - 1);
  at = (video_now(a) + 10 * v.fps) % v.frames;
  play(a, v, 1, 0.005f, BADGE_BOTTOM);
  assert(video_now(a) == at - at % v.key);
  // The picture is the frame in the palette's colours at the LIGHT setting, turned sideways.
  for (float light : {1.0f, 0.25f, 2.0f}) {
    play(a, v, 1, 0.005f, 0, light);
    assert(max_level() <= LED_MAX_LEVEL);
    for (int y = 0; y < WIDE_H; y++)
      for (int x = 0; x < WIDE_W; x++) {
        uint8_t want[3];
        badge_colour(light, v.palette[a.pix[y * WIDE_W + x]], want);
        const uint8_t *led = led_pixel(grb, LED_W - 1 - y, x);
        assert(led[1] == want[0] && led[0] == want[1] && led[2] == want[2]);
      }
  }
}

int main() {
  // A made-up video, two frames: all colour 1, then the same with pixel 64 in colour 2.
  static const uint8_t PALETTE[3][3] = {{0, 0, 0}, {1, 2, 3}, {4, 5, 6}};
  std::vector<uint8_t> data = {1};
  for (int left = VIDEO_N - 1; left > 0; left -= 64) data.push_back(0xC0 | ((left < 64 ? left : 64) - 1));
  size_t second = data.size();
  data.push_back(0x80 | 63);
  data.push_back(2);
  for (int left = VIDEO_N - 65; left > 0; left -= 64) data.push_back(0x80 | ((left < 64 ? left : 64) - 1));
  const uint32_t keys[] = {0};
  const Video tiny = {PALETTE, data.data(), keys, (uint32_t)data.size(), 3, 2, 2, 30};
  static VideoApp a;
  video_next(a, tiny);
  assert(a.at == second && a.next == 1);
  for (int i = 0; i < VIDEO_N; i++) assert(a.pix[i] == 1);
  video_next(a, tiny);
  assert(a.at == data.size() && a.next == 2);
  for (int i = 0; i < VIDEO_N; i++) assert(a.pix[i] == (i == 64 ? 2 : 1));

  // A file cut short, longer than it says, or with a wrong head is refused; wrong codes stay inside.
  Video v;
  size_t n;
  const uint8_t *file = badge_file("crysis.vid", n);
  assert(file && video_open(v, file, n) && !video_open(v, file, n - 1) && !video_open(v, file, 15) && !video_open(v, file, 0));
  std::vector<uint32_t> copy(n / 4 + 2);
  uint8_t *bad = (uint8_t *)copy.data();
  for (int i = 0; i < 3000; i++) {
    memcpy(bad, file, n);
    for (int k = 0; k < 6; k++) bad[rand() % (i % 2 ? 24 : 700)] = (uint8_t)rand();
    for (int k = 0; k < 200; k++) bad[rand() % n] = (uint8_t)rand();
    if (!video_open(v, bad, n)) continue;
    memset(&a, 0, sizeof a);
    play(a, v, 30, 0.05f), play(a, v, 5, 0.05f, BADGE_BOTTOM), play(a, v, 5, 0.05f, BADGE_TOP);
    video_seek(a, v, v.frames - 1), play(a, v, 30, 0.05f);
  }
  // The app: says it is loading, then plays; without the file it says so, and the middle button looks again.
  memset(&a, 0, sizeof a);
  BadgeFrame f = frame_of(1 / 60.0f);
  crysis_app_frame(&a, f, grb);
  assert(a.step == 1 && max_level() > 0);
  crysis_app_frame(&a, f, grb), crysis_app_frame(&a, f, grb);
  assert(a.step == 2 && video_now(a) == 0);
  memset(&a, 0, sizeof a);
  for (int i = 0; i < 5; i++) video_file_frame(a, "none.vid", f, grb);
  assert(a.step == 3 && max_level() > 0);
  BadgeFrame again = frame_of(1 / 60.0f, BADGE_MIDDLE);
  video_file_frame(a, "crysis.vid", again, grb), video_file_frame(a, "crysis.vid", f, grb);
  assert(a.step == 2);

  // Bad Apple's white is well below the cap (a white frame lights every LED), Doom's brightest pixels reach it.
  auto check = [](const char *name) {
    Video v;
    size_t n;
    const uint8_t *file = badge_file(name, n);
    assert(file && video_open(v, file, n));
    int white = check_video(v);
    check_app(v);
    printf("%s: %d frames in %u bytes\n", name, v.frames, (unsigned)n);
    return white;
  };
  int white = check("badapple.vid");
  assert(white >= 8 && white <= 10);
  assert(check("doomdemo.vid") == LED_MAX_LEVEL);
  check("crysis.vid");
  puts("video.h ok");
}
