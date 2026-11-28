#include <BoardSupport.h>
#include <Gravity.h>
#include <Hero.h>
#include <I18n.h>
#include <Logging.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "App.h"
#include "Art.h"

namespace {

constexpr const char* TAG = "GRAVITY";
constexpr uint32_t kFrameMs = 25, kHurtMs = 500;
// Play goes back to the menu after this time without input. A tilt change of kHandTilt is input.
constexpr uint32_t kIdleMs = 60000;
constexpr float kHandTilt = 0.02f, kSmooth = 0.35f;
// The hero is a ball of kHeroSize art pixels, one art pixel wider than its box in the game.
constexpr int kHeroSize = 9;
constexpr int kPatch = 64, kHeroBox = 44;
constexpr float kPi = 3.14159265f;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3; }

constexpr uint16_t kExit = rgb(130, 210, 174);

enum class Screen : uint8_t { Menu, Play, Paused, Result };

// A star shape with points tips. inner: the radius between the tips as a part of r.
void burst(LovyanGFX& c, float x, float y, float r, int points, float inner, uint16_t color) {
  for (int i = 0; i < 2 * points; ++i) {
    const float a0 = -kPi / 2 + i * kPi / points, a1 = a0 + kPi / points;
    const float r0 = i % 2 ? r * inner : r, r1 = i % 2 ? r : r * inner;
    c.fillTriangle(x, y, x + r0 * cosf(a0), y + r0 * sinf(a0), x + r1 * cosf(a1), y + r1 * sinf(a1), color);
  }
}

void stars(int y, int r, int filled) {
  for (int k = 0; k < gravity::kStars; ++k) {
    burst(ui::canvas(), ui::cx() + (k - 1) * r * 5 / 2, y, r, 5, 0.42f, k < filled ? ui::kAmber : ui::kDark);
  }
}

class GravityApp : public App {
 public:
  const AppInfo& info() const override {
    static const AppInfo i = {"gravity", tr(GRAVITY), kExit, icon::gravity};
    return i;
  }

  void boot() override {
    if (!prefs_.begin(info().id, false)) LOG_ERR(TAG, "NVS open failed");
    if (!shell::load(prefs_, "progress", progress_) || !progress_.valid()) progress_ = {};
  }

  void start() override {
    if (screen_ != Screen::Paused) screen_ = Screen::Menu;
    level_ = std::min(level_, progress_.selectable() - 1);
    noMemory_ = false;
  }

  // A level in progress waits on the pause screen.
  void stop() override {
    setImu(false);
    if (screen_ == Screen::Play) screen_ = hurtMs_ ? Screen::Menu : Screen::Paused;
    patch_.deleteSprite();
  }

  bool keepAwake() const override { return screen_ == Screen::Play; }

  uint32_t frameMs() const override { return screen_ == Screen::Play ? kFrameMs : 50; }

  void update(const ui::Input& in) override {
    const uint32_t now = millis();
    if (in.any()) activeMs_ = now;
    switch (screen_) {
      case Screen::Menu:
        if (in.blue) {
          shell::home();
        } else if (in.green) {
          play();
        } else if (in.swipeLeft || in.swipeRight) {
          const int next = std::clamp(level_ + (in.swipeLeft ? 1 : -1), 0, progress_.selectable() - 1);
          if (next != level_) {
            level_ = next;
            dirty = true;
          }
        }
        break;
      case Screen::Play:
        held_ = in.greenDown;
        if (in.blue || now - activeMs_ > kIdleMs) {
          menu();
        } else {
          jump_ = jump_ || in.green;
          toggle_ = toggle_ || (in.tap && hasBlocks());
          if (in.tap) hint_ = false;
        }
        break;
      case Screen::Paused:
        if (in.blue) {
          menu();
        } else if (in.green) {
          resume();
        }
        break;
      case Screen::Result:
        if (in.blue) {
          menu();
        } else if (in.green) {
          level_ = std::min(level_ + 1, gravity::kLevels - 1);
          play();
        }
        break;
    }
  }

  void draw() override {
    if (screen_ == Screen::Menu) {
      drawMenu();
      return;
    }
    paintLevel();
    if (screen_ == Screen::Paused) {
      drawHero(ui::target(ui::canvas()));
      ui::banner(tr(PAUSED), ui::cy(), ui::kGrey);
      ui::hints(ui::kHintsY, tr(BACK), tr(RESUME));
    } else if (screen_ == Screen::Result) {
      drawHero(ui::target(ui::canvas()));
      drawResult();
    }
  }

  void animate() override {
    if (screen_ != Screen::Play) return;
    const uint32_t now = millis();
    if (hurtMs_) {
      if (now - hurtMs_ >= kHurtMs) restart();
      return;
    }
    readTilt();
    if (std::hypot(tiltX_ - activeX_, tiltY_ - activeY_) > kHandTilt) {
      activeMs_ = now;
      activeX_ = tiltX_;
      activeY_ = tiltY_;
    }
    gravity::Controls c;
    c.jump = jump_;
    c.jumpHeld = held_;
    c.toggle = toggle_;
    c.ax = tiltX_;
    c.ay = tiltY_;
    jump_ = toggle_ = false;
    const uint8_t e = game_.step(c, now - stepMs_);
    stepMs_ = now;
    sound(e);
    const ui::Rect old = hero_;
    hero_ = heroRect();
    ui::pushFrame([&] {
      if (hintShown_ && !hint_) {
        hintShown_ = false;
        flush(paintHintArea());
      }
      if (e & gravity::kStar) repaintStars();
      if (e & gravity::kToggle) repaintBlocks();
      const int x0 = std::min(old.x, hero_.x), y0 = std::min(old.y, hero_.y);
      flush({x0, y0, std::max(old.x + old.w, hero_.x + hero_.w) - x0, std::max(old.y + old.h, hero_.y + hero_.h) - y0});
    });
    if (e & gravity::kDead) hurtMs_ = now;
    if (e & gravity::kExit) finish();
  }

  void clearData() override {
    App::clearData();
    progress_ = {};
    level_ = 0;
    // The paused game holds an old level.
    screen_ = Screen::Menu;
    dirty = true;
  }

  // With USB, a screen off keeps the app open. Then the level pauses as when the user leaves the app.
  void background() override {
    if (screen_ == Screen::Play && board::light() == board::Light::Off) stop();
  }

 private:
  const gravity::Level& map() const { return gravity::level(level_); }

  bool hasBlocks() const {
    for (const char* row : map().rows) {
      if (strpbrk(row, "ab")) return true;
    }
    return false;
  }

  void menu() {
    setImu(false);
    screen_ = Screen::Menu;
    dirty = true;
  }

  void play() {
    hint_ = hasBlocks();
    LOG_INF(TAG, "Level %d", level_ + 1);
    game_.start(map());
    hurtMs_ = 0;
    resume();
  }

  void resume() {
    if (!allocate()) {
      menu();
      return;
    }
    setImu(true);
    jump_ = toggle_ = false;
    stepMs_ = activeMs_ = millis();
    hero_ = heroRect();
    screen_ = Screen::Play;
    dirty = true;
  }

  void restart() {
    game_.start(map());
    hurtMs_ = 0;
    jump_ = toggle_ = false;
    stepMs_ = activeMs_ = millis();
    hero_ = heroRect();
    dirty = true;
  }

  void finish() {
    setImu(false);
    record_ = progress_.record(level_, game_.stars());
    shell::save(prefs_, "progress", progress_);
    LOG_INF(TAG, "Level %d with %d stars%s", level_ + 1, game_.stars(), record_ ? ", best" : "");
    screen_ = Screen::Result;
    dirty = true;
  }

  // A failed start leaves imuOn_ false, so the next level tries again.
  void setImu(bool on) {
    if (on == imuOn_) return;
    if (on && !board::imuOn()) return;
    if (!on) board::imuOff();
    imuOn_ = on;
    haveTilt_ = false;
  }

  void readTilt() {
    float x, y;
    if (!imuOn_ || !board::tilt(x, y)) {
      // Without a reading the hero must not fall on with the last tilt.
      tiltX_ = tiltY_ = 0;
      haveTilt_ = false;
      return;
    }
    tiltX_ = haveTilt_ ? tiltX_ + (x - tiltX_) * kSmooth : x;
    tiltY_ = haveTilt_ ? tiltY_ + (y - tiltY_) * kSmooth : y;
    haveTilt_ = true;
  }

  void sound(uint8_t e) {
    if (e & gravity::kExit) {
      board::beep(880, 120);
      board::beep(1320, 300);
      board::vibrate(80);
    } else if (e & gravity::kDead) {
      board::beep(196, 300);
      board::vibrate(200);
    } else if (e & gravity::kBlocked) {
      board::beep(220, 80);
      board::vibrate(40);
    } else if (e & gravity::kStar) {
      board::beep(1568, 30, 0);
      board::beep(2093, 60, 0);
    } else if (e & gravity::kToggle) {
      board::beep(1200, 20, 0);
    } else if (e & gravity::kJump) {
      board::beep(880, 25, 0);
    } else if (e & gravity::kLand) {
      board::vibrate(12);
    }
  }

  bool allocate() {
    if (!patch_.getBuffer()) {
      patch_.setColorDepth(16);
      patch_.createSprite(kPatch, kPatch);
    }
    noMemory_ = !patch_.getBuffer();
    if (noMemory_) LOG_ERR(TAG, "Patch alloc failed");
    return !noMemory_;
  }

  void paintLevel() {
    ui::clear();
    hintShown_ = false;
    for (int row = 0; row < gravity::kGrid; ++row) {
      for (int col = 0; col < gravity::kGrid; ++col) paintTile(col, row);
    }
    hintShown_ = hint_ && screen_ == Screen::Play;
    if (hintShown_) paintHintArea();
  }

  // The tap hint shows on levels with blocks until the first tap.
  ui::Rect hintRect() const {
    const int w = static_cast<int>(strlen(tr(GRAVITY_TAP))) * 12 + 16;
    return {(ui::cx() - w / 2) & ~1, ui::kHintsY - 14, w, 28};
  }

  // Paints the tiles under the tap hint, then the hint when it shows. Returns the area of the tiles.
  ui::Rect paintHintArea() {
    const ui::Rect h = hintRect();
    const int n = gravity::kTile, left = h.x / n, top = h.y / n, right = (h.x + h.w - 1) / n, bottom = (h.y + h.h - 1) / n;
    const bool shown = hintShown_;
    hintShown_ = false;
    for (int row = top; row <= bottom; ++row) {
      for (int col = left; col <= right; ++col) paintTile(col, row);
    }
    hintShown_ = shown;
    if (shown) {
      ui::dim(ui::target(ui::canvas()), h.x, h.y, h.w, h.h);
      ui::pixelText(tr(GRAVITY_TAP), ui::cx(), ui::kHintsY, 2, TFT_WHITE);
    }
    return {left * n, top * n, (right - left + 1) * n, (bottom - top + 1) * n};
  }

  // Paints the tile on the canvas. Returns the area to push: a tile under the shown hint also paints the hint again.
  ui::Rect paintTile(int col, int row) {
    gravity::art::paintTile(ui::target(ui::canvas()), game_, map(), col, row, gravity::art::palette(level_));
    const int n = gravity::kTile, x = col * n, y = row * n;
    const ui::Rect h = hintRect();
    if (hintShown_ && x < h.x + h.w && x + n > h.x && y < h.y + h.h && y + n > h.y) return paintHintArea();
    return {x, y, n, n};
  }

  // A step can take a star and leave its tile in the same frame, so all taken stars get a repaint.
  void repaintStars() {
    for (int row = 0; row < gravity::kGrid; ++row) {
      for (int col = 0; col < gravity::kGrid; ++col) {
        if (gravity::tile(map(), col, row) == gravity::Tile::Star && !game_.starLeft(col, row)) {
          flush(paintTile(col, row));
        }
      }
    }
  }

  // Paints the blocks, then pushes them in one area.
  void repaintBlocks() {
    int left = gravity::kGrid, top = gravity::kGrid, right = -1, bottom = -1;
    for (int row = 0; row < gravity::kGrid; ++row) {
      for (int col = 0; col < gravity::kGrid; ++col) {
        const char t = map().rows[row][col];
        if (t != 'a' && t != 'b') continue;
        paintTile(col, row);
        left = std::min(left, col);
        top = std::min(top, row);
        right = std::max(right, col);
        bottom = std::max(bottom, row);
      }
    }
    const int n = gravity::kTile;
    if (right >= 0) flush({left * n, top * n, (right - left + 1) * n, (bottom - top + 1) * n});
  }

  ui::Rect heroRect() const {
    return {static_cast<int>(game_.x()) - kHeroBox / 2, static_cast<int>(game_.y()) - kHeroBox / 2, kHeroBox, kHeroBox};
  }

  void drawHero(const ui::Target& t) {
    ui::hero(t, game_.x(), game_.y(), game_.upX(), game_.upY(), game_.facing(), game_.dead(), kHeroSize);
  }

  void flush(const ui::Rect& r) {
    ui::pushArea(patch_, r, [this](M5Canvas& p, int x0, int y0) {
      if (hero_.x < x0 + kPatch && hero_.x + hero_.w > x0 && hero_.y < y0 + kPatch && hero_.y + hero_.h > y0) {
        drawHero(ui::target(p, x0, y0));
      }
    });
  }

  int totalStars() const {
    int n = 0;
    for (int i = 0; i < gravity::kLevels; ++i) n += progress_.best[i];
    return n;
  }

  void drawMenu() {
    ui::clear();
    ui::text(tr(GRAVITY), ui::cx(), 70, &fonts::DejaVu24);
    char line[48];
    snprintf(line, sizeof(line), tr(FMT_LEVEL), level_ + 1);
    ui::text(line, ui::cx(), 140, &fonts::DejaVu40);
    stars(195, 18, progress_.best[level_]);
    snprintf(line, sizeof(line), tr(FMT_STARS), totalStars(), gravity::kStars * gravity::kLevels);
    ui::text(line, ui::cx(), 236, &fonts::DejaVu18, ui::kGrey);
    if (noMemory_) {
      ui::text(tr(OUT_OF_MEMORY), ui::cx(), 300, &fonts::DejaVu18, ui::kRed);
    } else {
      ui::text(tr(GRAVITY_TILT), ui::cx(), 280, &fonts::DejaVu18);
      ui::text(tr(GREEN_JUMP), ui::cx(), 310, &fonts::DejaVu18);
      if (hasBlocks()) tapLine(345);
    }
    ui::hints(ui::kHintsY, tr(BACK), tr(START));
    ui::pageDots(level_, progress_.selectable());
  }

  // The tap line shows a solid orange block and an open pink block before the text.
  void tapLine(int y) {
    auto& c = ui::canvas();
    c.setFont(&fonts::DejaVu18);
    const int n = gravity::kTile, gap = 8, w = 2 * n + gap + c.textWidth(tr(GRAVITY_TAP));
    const int ax = (ui::cx() - w / 2) / ui::kArt, ay = (y - n / 2) / ui::kArt;
    gravity::art::block(ui::target(c), ax, ay, gravity::Tile::BlockA, true);
    gravity::art::block(ui::target(c), ax + n / ui::kArt, ay, gravity::Tile::BlockB, false);
    ui::text(tr(GRAVITY_TAP), ax * ui::kArt + 2 * n + gap, y, &fonts::DejaVu18, ui::kAmber, middle_left);
  }

  void drawResult() {
    constexpr int kW = 300, kTop = 140, kH = 190;
    auto& c = ui::canvas();
    c.fillRoundRect(ui::cx() - kW / 2, kTop, kW, kH, 18, record_ ? ui::kAmber : ui::kGrey);
    c.fillRoundRect(ui::cx() - kW / 2 + 3, kTop + 3, kW - 6, kH - 6, 15, TFT_BLACK);
    char line[24];
    snprintf(line, sizeof(line), tr(FMT_LEVEL), level_ + 1);
    ui::text(line, ui::cx(), kTop + 32, &fonts::DejaVu24);
    stars(kTop + 82, 22, game_.stars());
    if (record_) ui::text(tr(NEW_BEST), ui::cx(), kTop + 126, &fonts::DejaVu18, ui::kAmber);
    ui::hints(kTop + kH - 26, tr(BACK), level_ < gravity::kLevels - 1 ? tr(NEXT_LEVEL) : tr(RETRY));
  }

  Preferences prefs_;
  gravity::Progress progress_;
  gravity::Game game_;
  Screen screen_ = Screen::Menu;
  M5Canvas patch_{&M5.Display};
  ui::Rect hero_ = {};
  int level_ = 0;
  bool imuOn_ = false, haveTilt_ = false, noMemory_ = false, record_ = false, hint_ = false, hintShown_ = false;
  bool jump_ = false, held_ = false, toggle_ = false;
  float tiltX_ = 0, tiltY_ = 0, activeX_ = 0, activeY_ = 0;
  uint32_t stepMs_ = 0, activeMs_ = 0, hurtMs_ = 0;
};

}  // namespace

App& gravityApp() {
  static GravityApp a;
  return a;
}
