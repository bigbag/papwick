#include <BoardSupport.h>
#include <Hero.h>
#include <I18n.h>
#include <Logging.h>
#include <Ring.h>
#include <esp_random.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "App.h"
#include "Art.h"

namespace {

constexpr const char* TAG = "RING";
constexpr uint32_t kFrameMs = 25, kOverMs = 900;
constexpr int kPatch = 64, kHeroBox = 30;
// A cell repaint covers the band from the coins to the screen edge.
constexpr float kSkyR = 118, kEdgeR = 236;
// The HUD reaches lower than its center line for the jump hint.
constexpr int kHudW = 170, kHudTop = 45, kHudH = 120;
constexpr float kSmooth = 0.35f;
// The hero is kHeroSize art pixels wide, so its center is kHeroSize screen pixels above the ground.
constexpr int kHeroSize = 11;
constexpr int kZeroSamples = 4;

constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) { return (r >> 3) << 11 | (g >> 2) << 5 | b >> 3; }

constexpr uint16_t kGroundTop = rgb(217, 98, 117), kCream = rgb(243, 230, 204), kCoin = rgb(215, 171, 103);

enum class Screen : uint8_t { Menu, Play, Paused, Over };

float polarX(float r, float a) { return ui::cx() + r * cosf(a); }
float polarY(float r, float a) { return ui::cy() + r * sinf(a); }

class RingApp : public App {
 public:
  const AppInfo& info() const override {
    static const AppInfo i = {"ring", tr(RING_RUN), kGroundTop, icon::ring};
    return i;
  }

  void boot() override {
    if (!prefs_.begin(info().id, false)) LOG_ERR(TAG, "NVS open failed");
    if (!shell::load(prefs_, "progress", progress_) || !progress_.valid()) progress_ = {};
  }

  void start() override {
    if (screen_ != Screen::Paused) screen_ = Screen::Menu;
    noMemory_ = false;
  }

  void stop() override {
    setImu(false);
    if (screen_ == Screen::Play && run_.dead()) {
      record();
      screen_ = Screen::Menu;
    } else if (screen_ == Screen::Play) {
      screen_ = Screen::Paused;
    }
    patch_.deleteSprite();
  }

  // With USB, a screen off keeps the app open. Then the run pauses as when the user leaves the app.
  void background() override {
    if (screen_ == Screen::Play && board::light() == board::Light::Off) stop();
  }

  bool keepAwake() const override { return screen_ == Screen::Play; }

  uint32_t frameMs() const override { return screen_ == Screen::Play ? kFrameMs : 50; }

  void update(const ui::Input& in) override {
    switch (screen_) {
      case Screen::Menu:
        if (in.blue) {
          shell::home();
        } else if (in.green) {
          newRun();
        }
        break;
      case Screen::Play:
        held_ = in.greenDown;
        if (in.blue && !run_.dead()) {
          pause();
        } else {
          jump_ = jump_ || in.green;
          dash_ = dash_ || in.tap;
        }
        break;
      case Screen::Paused:
        if (in.blue) {
          over();
        } else if (in.green) {
          resume();
        }
        break;
      case Screen::Over:
        if (in.blue) {
          screen_ = Screen::Menu;
          dirty = true;
        } else if (in.green) {
          newRun();
        }
        break;
    }
  }

  void draw() override {
    if (screen_ == Screen::Menu) {
      drawMenu();
      return;
    }
    paintWorld();
    if (screen_ == Screen::Play) return;
    drawHero(ui::target(ui::canvas()));
    if (screen_ == Screen::Paused) {
      panel(tr(PAUSED), nullptr, tr(RESUME));
    } else {
      char line[32];
      snprintf(line, sizeof(line), tr(FMT_BEST), static_cast<unsigned long>(progress_.best));
      panel(tr(GAME_OVER), newBest_ ? tr(NEW_BEST) : line, tr(RETRY));
    }
  }

  void animate() override {
    if (screen_ != Screen::Play) return;
    const uint32_t now = millis();
    if (run_.dead()) {
      if (now - deadMs_ >= kOverMs) over();
      return;
    }
    readTilt();
    ring::Controls c;
    c.jump = jump_;
    c.jumpHeld = held_;
    c.dash = dash_;
    jump_ = dash_ = false;
    const float a = ring::angle(run_.pos());
    if (zeroSamples_ == kZeroSamples) c.tilt = (tiltX_ - zeroX_) * sinf(a) - (tiltY_ - zeroY_) * cosf(a);
    const uint8_t e = run_.step(c, now - stepMs_);
    stepMs_ = now;
    if (e & ring::kDead) deadMs_ = now;
    if (e & ring::kJump) hint_ = false;
    sound(e);
    const ui::Rect old = hero_;
    hero_ = heroRect();
    ui::pushFrame([&] {
      const uint64_t changed = run_.takeChanged();
      for (int j = 0; j < ring::kCells; ++j) {
        if (changed >> j & 1) flush(paintSlot(j));
      }
      if (run_.score() != hudScore_ || run_.coins() != hudCoins_ || hint_ != hudHint_) flush(paintHud());
      const int x0 = std::min(old.x, hero_.x), y0 = std::min(old.y, hero_.y);
      flush({x0, y0, std::max(old.x + old.w, hero_.x + hero_.w) - x0, std::max(old.y + old.h, hero_.y + hero_.h) - y0});
    });
  }

  void clearData() override {
    App::clearData();
    progress_ = {};
    if (screen_ != Screen::Play) screen_ = Screen::Menu;
    dirty = true;
  }

 private:
  void newRun() {
    run_.start(esp_random());
    LOG_INF(TAG, "Run starts");
    newBest_ = false;
    hint_ = true;
    resume();
  }

  void resume() {
    if (!allocate()) {
      screen_ = Screen::Menu;
      dirty = true;
      return;
    }
    setImu(true);
    zeroSamples_ = 0;
    jump_ = dash_ = false;
    stepMs_ = millis();
    hero_ = heroRect();
    screen_ = Screen::Play;
    dirty = true;
  }

  void pause() {
    setImu(false);
    screen_ = Screen::Paused;
    dirty = true;
  }

  void over() {
    setImu(false);
    record();
    if (newBest_) board::beep(1760, 200);
    screen_ = Screen::Over;
    dirty = true;
  }

  void record() {
    LOG_INF(TAG, "Run ends at %lu with %d coins", static_cast<unsigned long>(run_.score()), run_.coins());
    if (!progress_.record(run_.score())) return;
    newBest_ = true;
    shell::save(prefs_, "progress", progress_);
  }

  // A failed start leaves imuOn_ false. Then the run goes on without the tilt.
  void setImu(bool on) {
    if (on == imuOn_) return;
    if (on && !board::imuOn()) return;
    if (!on) board::imuOff();
    imuOn_ = on;
    haveTilt_ = false;
  }

  // The tilt at the start of a run is the zero, so each hand position works.
  void readTilt() {
    float x, y;
    if (!imuOn_ || !board::tilt(x, y)) return;
    tiltX_ = haveTilt_ ? tiltX_ + (x - tiltX_) * kSmooth : x;
    tiltY_ = haveTilt_ ? tiltY_ + (y - tiltY_) * kSmooth : y;
    haveTilt_ = true;
    // The first readings after the sensor starts can be off, so the zero is the smoothed tilt after a few readings.
    if (zeroSamples_ < kZeroSamples && ++zeroSamples_ == kZeroSamples) {
      zeroX_ = tiltX_;
      zeroY_ = tiltY_;
    }
  }

  void sound(uint8_t e) {
    if (e & ring::kDead) {
      board::beep(196, 300);
      board::vibrate(200);
    } else if (e & ring::kDash) {
      board::beep(523, 30, 0);
      board::beep(1046, 80, 0);
    } else if (e & ring::kCoin) {
      board::beep(1568, 30, 0);
      board::beep(2093, 50, 0);
    } else if (e & ring::kJump) {
      board::beep(880, 25, 0);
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

  void paintTrack(const ui::Rect& r) {
    ring::art::track(ui::target(ui::canvas()), run_, ui::cx(), ui::cy(), r.x, r.y, r.w, r.h);
  }

  void paintWorld() {
    ring::art::sky(ui::target(ui::canvas()), 0, 0, ui::canvas().width(), ui::canvas().height());
    paintTrack({0, 0, ui::canvas().width(), ui::canvas().height()});
    // The full push after this paint shows all slots, so the next frame does not push them again.
    run_.takeChanged();
    paintHud();
  }

  // Paints the area of ring slot j on the canvas. Returns the area.
  ui::Rect paintSlot(int j) {
    const float a0 = ring::angle(j + 1), a1 = ring::angle(j);
    float left = 1e9f, top = 1e9f, right = -1e9f, bottom = -1e9f;
    for (const float r : {kSkyR, kEdgeR}) {
      for (const float a : {a0, ring::angle(j + 0.5f), a1}) {
        left = std::min(left, polarX(r, a));
        right = std::max(right, polarX(r, a));
        top = std::min(top, polarY(r, a));
        bottom = std::max(bottom, polarY(r, a));
      }
    }
    const ui::Rect r = {static_cast<int>(left) - 2, static_cast<int>(top) - 2, static_cast<int>(right - left) + 5,
                        static_cast<int>(bottom - top) + 5};
    paintTrack(r);
    return r;
  }

  ui::Rect paintHud() {
    hudScore_ = run_.score();
    hudCoins_ = run_.coins();
    hudHint_ = hint_;
    const ui::Rect r = {ui::cx() - kHudW / 2, ui::cy() - kHudTop, kHudW, kHudH};
    ring::art::sky(ui::target(ui::canvas()), r.x, r.y, r.w, r.h);
    char line[16];
    snprintf(line, sizeof(line), "%lu", static_cast<unsigned long>(hudScore_));
    ui::pixelText(line, ui::cx(), ui::cy() - 12, 4, kCream);
    snprintf(line, sizeof(line), "%d", hudCoins_);
    ring::art::coin(ui::target(ui::canvas()), (ui::cx() - 22) / ui::kArt, (ui::cy() + 20) / ui::kArt);
    ui::pixelText(line, ui::cx() - 2, ui::cy() + 28, 2, kCoin, middle_left);
    if (hint_) ui::pixelText(tr(GREEN_JUMP), ui::cx(), ui::cy() + 60, 2, ui::kGreen);
    return r;
  }

  float heroAngle() const { return ring::angle(run_.pos()); }

  ui::Rect heroRect() const {
    const float a = heroAngle(), r = ring::kGroundR - run_.height() - kHeroSize;
    return {static_cast<int>(polarX(r, a)) - kHeroBox / 2, static_cast<int>(polarY(r, a)) - kHeroBox / 2, kHeroBox,
            kHeroBox};
  }

  void drawHero(const ui::Target& t) {
    const float a = heroAngle(), r = ring::kGroundR - run_.height() - kHeroSize;
    ui::hero(t, polarX(r, a), polarY(r, a), -cosf(a), -sinf(a), 1, run_.dead(), kHeroSize);
  }

  void flush(const ui::Rect& r) {
    ui::pushArea(patch_, r, [this](M5Canvas& p, int x0, int y0) {
      if (hero_.x < x0 + kPatch && hero_.x + hero_.w > x0 && hero_.y < y0 + kPatch && hero_.y + hero_.h > y0) {
        drawHero(ui::target(p, x0, y0));
      }
    });
  }

  // A panel in the center with a title, an optional line and the button hints.
  void panel(const char* title, const char* line, const char* green) {
    constexpr int kW = 300, kH = 170;
    auto& c = ui::canvas();
    const int top = ui::cy() - kH / 2;
    c.fillRoundRect(ui::cx() - kW / 2, top, kW, kH, 18, newBest_ ? ui::kAmber : ui::kGrey);
    c.fillRoundRect(ui::cx() - kW / 2 + 3, top + 3, kW - 6, kH - 6, 15, TFT_BLACK);
    ui::text(title, ui::cx(), top + 36, &fonts::DejaVu24);
    char score[16];
    snprintf(score, sizeof(score), "%lu", static_cast<unsigned long>(run_.score()));
    ui::text(score, ui::cx(), top + 78, &fonts::DejaVu40, kCream);
    if (line) ui::text(line, ui::cx(), top + 114, &fonts::DejaVu18, newBest_ ? ui::kAmber : ui::kGrey);
    ui::hints(top + kH - 24, tr(BACK), green);
  }

  void drawMenu() {
    ui::clear();
    ui::text(tr(RING_RUN), ui::cx(), 70, &fonts::DejaVu24);
    char line[32];
    snprintf(line, sizeof(line), tr(FMT_BEST), static_cast<unsigned long>(progress_.best));
    ui::text(line, ui::cx(), 125, &fonts::DejaVu24, kCoin);
    ui::text(tr(RING_JUMP), ui::cx(), 190, &fonts::DejaVu18, ui::kGrey);
    ui::text(tr(RING_TILT), ui::cx(), 222, &fonts::DejaVu18, ui::kGrey);
    snprintf(line, sizeof(line), tr(FMT_RING_DASH), ring::kDashCost);
    ui::text(line, ui::cx(), 254, &fonts::DejaVu18, ui::kGrey);
    if (noMemory_) {
      ui::text(tr(OUT_OF_MEMORY), ui::cx(), 330, &fonts::DejaVu18, ui::kRed);
    } else {
      ui::canvas().fillRect(ui::cx() - 60, 346, 120, 4, kGroundTop);
      ui::hero(ui::target(ui::canvas()), ui::cx(), 346 - kHeroSize, 0, -1, 1, false, kHeroSize);
    }
    ui::hints(ui::kHintsY, tr(BACK), tr(START));
  }

  Preferences prefs_;
  ring::Progress progress_;
  ring::Run run_;
  Screen screen_ = Screen::Menu;
  M5Canvas patch_{&M5.Display};
  ui::Rect hero_ = {};
  bool imuOn_ = false, haveTilt_ = false, noMemory_ = false, newBest_ = false, hint_ = false, hudHint_ = false;
  bool jump_ = false, held_ = false, dash_ = false;
  float tiltX_ = 0, tiltY_ = 0, zeroX_ = 0, zeroY_ = 0;
  uint32_t stepMs_ = 0, deadMs_ = 0, hudScore_ = 0;
  int zeroSamples_ = 0;
  int hudCoins_ = 0;
};

}  // namespace

App& ringApp() {
  static RingApp a;
  return a;
}
