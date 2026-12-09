// Runs the firmware UI on the PC and saves each screen of the tour as a PNG file.
// Usage: screens <output directory>
#include <M5Unified.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "Host.h"
#include "apps/fitness/App.h"
#include "shell/Shell.h"

extern "C" void* tdefl_write_image_to_png_file_in_memory(const void* image, int w, int h, int chans, size_t* len);
void setup();
void loop();

namespace {

std::string outDir;
int failed = 0;

// Runs the shell loop for ms of device time, so that the app draws and animates.
void run(uint32_t ms = 400) {
  const uint32_t end = host::ms + ms;
  while (host::ms < end) {
    loop();
    host::ms += 5;
  }
}

void send(board::Input in, uint32_t ms = 400) {
  host::next = in;
  run(ms);
}

board::Input at(int x, int y) {
  board::Input in;
  in.x = x;
  in.y = y;
  return in;
}

void tap(int x, int y, uint32_t ms = 400) {
  board::Input in = at(x, y);
  in.tap = true;
  send(in, ms);
}

void hold(int x, int y) {
  board::Input in = at(x, y);
  in.hold = true;
  send(in);
}

// d is one of "lrud".
void swipe(char d) {
  board::Input in;
  in.swipeLeft = d == 'l';
  in.swipeRight = d == 'r';
  in.swipeUp = d == 'u';
  in.swipeDown = d == 'd';
  in.distance = 120;
  send(in);
}

void swipes(const char* ds) {
  for (; *ds; ++ds) swipe(*ds);
}

void blue() {
  board::Input in;
  in.blue = true;
  send(in);
}

void green(uint32_t ms = 400) {
  board::Input in;
  in.green = true;
  send(in, ms);
}

// Taps row i of ui::rowsDraw(), which starts at y 118 with a pitch of 52 px.
void row(int i) { tap(234, 118 + 52 * i + 20); }

void open(const char* id) {
  int count = 0;
  App* const* apps = shell::apps(count);
  for (int i = 0; i < count; ++i) {
    if (strcmp(apps[i]->info().id, id) == 0) {
      shell::open(*apps[i]);
      run();
      return;
    }
  }
  fprintf(stderr, "No app '%s'\n", id);
  ++failed;
}

// Saves the display. The pixels outside the round screen (466 px wide) are transparent.
void shot(const char* name) {
  const int w = M5.Display.width(), h = M5.Display.height();
  const float c = (w - 1) / 2.0f, r = 233.0f;
  std::vector<uint8_t> rgba(w * h * 4);
  std::vector<lgfx::bgr888_t> row(w);
  for (int y = 0; y < h; ++y) {
    M5.Display.readRect(0, y, w, 1, row.data());
    for (int x = 0; x < w; ++x) {
      uint8_t* p = &rgba[(y * w + x) * 4];
      const float edge = r + 0.5f - std::hypot(x - c, y - c);
      p[0] = row[x].r;
      p[1] = row[x].g;
      p[2] = row[x].b;
      p[3] = static_cast<uint8_t>(std::clamp(edge, 0.0f, 1.0f) * 255);
    }
  }
  size_t len = 0;
  void* png = tdefl_write_image_to_png_file_in_memory(rgba.data(), w, h, 4, &len);
  const std::string path = outDir + "/" + name + ".png";
  FILE* f = fopen(path.c_str(), "wb");
  if (!png || !f || fwrite(png, 1, len, f) != len) {
    fprintf(stderr, "Write %s failed\n", path.c_str());
    ++failed;
  }
  if (f) fclose(f);
  free(png);
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 2) {
    fprintf(stderr, "Usage: screens <output directory>\n");
    return 2;
  }
  outDir = argv[1];
  M5.Display.setColorDepth(16);
  if (!M5.Display.createSprite(468, 468)) return 1;
  setup();
  run(1000);
  shot("home");
  hold(234, 215);
  shot("home-move");
  blue();
  board::Input power;
  power.redDouble = true;
  send(power);
  shot("power-off");
  blue();

  shell::open(settingsApp());
  run();
  shot("settings-device");
  swipe('l');
  shot("settings-time");
  row(0);
  shot("settings-zone");
  blue();
  row(1);
  shot("settings-set-time");
  blue();
  swipe('l');
  shot("settings-wifi");
  swipe('l');
  shot("settings-apps");
  row(1);
  shot("settings-app");
  blue();
  for (int i = 0; i < 3; ++i) swipe('l');
  shot("settings-about");
  row(4);
  shot("settings-reset");
  blue();

  open("fit");
  shot("workout-welcome");
  green();
  shot("workout-safety");
  green();
  shot("workout-sex");
  tap(234, 219);
  shot("workout-age");
  for (int i = 0; i < 4; ++i) green();
  shot("workout-pushups");
  tap(234, 259);
  tap(234, 299);
  shot("workout-result");
  green();
  shot("workout-home");
  tap(117, 313);
  shot("workout-weight");
  blue();
  tap(233, 313);
  shot("workout-stats");
  blue();
  tap(349, 313);
  shot("workout-settings");
  blue();
  green(15000);
  shot("workout-exercise");
  blue();
  shot("workout-paused");
  green();
  // Green skips each step. The end of the workout counts it.
  const auto workouts = app::progress.workouts;
  for (int i = 0; i < 100 && app::progress.workouts == workouts; ++i) green();
  shot("workout-feedback");
  green();

  open("g2048");
  swipes("lurdlu");
  shot("g2048");
  green();
  shot("g2048-new");
  blue();

  open("pomodoro");
  shot("pomodoro");
  green(125000);
  shot("pomodoro-focus");
  hold(234, 234);
  shot("pomodoro-reset");
  blue();

  open("stopwatch");
  shot("stopwatch");
  green(21300);
  tap(234, 234, 19800);
  tap(234, 234, 23400);
  tap(234, 234, 12000);
  shot("stopwatch-laps");
  green();

  open("connect4");
  for (int col : {3, 2, 4}) tap(73 + 46 * col + 23, 204, 2000);
  shot("connect4");
  green();
  shot("connect4-new");
  blue();

  open("lights");
  shot("lights");

  open("sokoban");
  shot("sokoban-menu");
  green();
  swipes("drd");
  shot("sokoban");

  open("minigolf");
  green();
  shot("minigolf-calibrate");
  green(2500);
  shot("minigolf-menu");
  green();
  shot("minigolf-ready");
  green(1500);
  shot("minigolf-play");
  blue();

  open("ring");
  shot("ring-menu");
  green(1500);
  shot("ring-play");
  blue();
  shot("ring-paused");
  green(20000);
  shot("ring-over");
  blue();

  open("gravity");
  shot("gravity-menu");
  green(1500);
  shot("gravity-play");
  blue();

  open("magicball");
  shot("magicball");
  green(4000);
  shot("magicball-answer");

  open("talk");
  run(1000);
  shot("talk");

  open("noise");
  run(3000);
  shot("noise");
  hold(234, 234);
  run(1000);
  shot("noise-calibrate");
  blue();

  return failed ? 1 : 0;
}
