#include <BoardSupport.h>
#include <I18n.h>
#include <Logging.h>
#include <MagicBall.h>
#include <esp_random.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

#include "App.h"

namespace {

constexpr const char* TAG = "BALL";
constexpr float kPi = 3.14159265f;
constexpr int kPatch = 64;
// The answer die is a triangle around the screen center. Its corners stay 33 px inside the round edge.
constexpr int kDieR = 200;
// The two text lines sit below the center of the die, where the triangle is wider.
constexpr int kLine = 44, kTextDy = 16;
// The liquid is dark blue to kDeep px from the center, then it gets darker to black at kEdge px.
constexpr int kDeep = 120, kEdge = 234;
constexpr ui::Rgb kLiquid{8, 10, 42}, kBlack{0, 0, 4}, kDie{52, 40, 150}, kInk{235, 235, 245};
// The liquid colors by the square of the distance from the center, in steps of 256.
constexpr int kRamp = kEdge * kEdge / 256 + 1;

static_assert(static_cast<int>(StrId::STR_BALL_WAKE_UP) - static_cast<int>(StrId::STR_BALL_FLOOR_IT) + 1 ==
                  magicball::kTexts,
              "I18n needs one text for each answer");

uint16_t color(ui::Rgb c) { return lgfx::color565(c.r, c.g, c.b); }

ui::Rect unite(const ui::Rect& a, const ui::Rect& b) {
  if (a.w <= 0) return b;
  if (b.w <= 0) return a;
  const int x = std::min(a.x, b.x), y = std::min(a.y, b.y);
  return {x, y, std::max(a.x + a.w, b.x + b.w) - x, std::max(a.y + a.h, b.y + b.h) - y};
}

class MagicBallApp : public App {
 public:
  const AppInfo& info() const override {
    static const AppInfo i = {"magicball", tr(MAGIC_BALL), lgfx::color565(150, 140, 240), icon::ball};
    return i;
  }

  void boot() override {
    ball_ = magicball::Ball(esp_random());
    for (int i = 0; i < kRamp; ++i) {
      const float t = std::clamp((sqrtf(i * 256.0f + 128) - kDeep) / (kEdge - kDeep), 0.0f, 1.0f);
      ramp_[i] = ui::mix(kLiquid, kBlack, t * t);
    }
  }

  void start() override {
    imuFailed_ = false;
    setImu(true);
    allocate();
  }

  void stop() override {
    setImu(false);
    patch_.deleteSprite();
  }

  uint32_t frameMs() const override { return ball_.moving() ? 33 : 50; }

  void update(const ui::Input& in) override {
    if (in.blue) {
      shell::home();
      return;
    }
    if (in.green || in.tap) ball_.ask(millis());
  }

  void draw() override {
    paintLiquid({0, 0, ui::canvas().width(), ui::canvas().height()});
    shown_ = {};
    paintDie(ball_.update(millis()));
    hints_ = showHints();
    if (!hints_) return;
    ui::text(tr(BALL_HINT), ui::cx(), ui::cy(), &fonts::DejaVu18, ui::kGrey);
    ui::hints(ui::kHintsY, tr(BACK), tr(ASK));
  }

  void animate() override {
    const uint32_t now = millis();
    setImu(true);
    float g;
    if (imuOn_ && board::accel(g)) {
      // A shake is input, so the screen stays on.
      if (ball_.sample(g, now)) board::wake();
    } else if (imuOn_) {
      ball_.settle();
    }
    if (ball_.moving()) ball_.setHour(localHour());
    const float v = ball_.update(now);
    const int a = ball_.answer();
    if (a != soundAnswer_) {
      soundAnswer_ = a;
      board::vibrate(30);
      // The motor shakes the sensor too.
      ball_.settle();
      board::beep(262, 50, 0);
      board::beep(392, 70);
    }
    if (showHints() == hints_ && v == paintedV_ && a == paintedA_) return;
    if (showHints() != hints_ || !patch_.getBuffer()) {
      dirty = true;
      return;
    }
    const ui::Rect r = paintDie(v);
    if (r.w > 0) ui::pushFrame([&] { ui::pushArea(patch_, r, [](M5Canvas&, int, int) {}); });
  }

  // With USB, a screen off keeps the app open. The sensor then needs no power.
  void background() override {
    if (board::light() == board::Light::Off) setImu(false);
  }

 private:
  // The empty ball shows the hints. After the first answer, the screen shows only the ball.
  bool showHints() const { return ball_.answer() < 0 && !ball_.moving(); }

  static int localHour() {
    if (!board::clockValid()) return -1;
    const time_t now = time(nullptr);
    tm local;
    localtime_r(&now, &local);
    return local.tm_hour;
  }

  void paintLiquid(const ui::Rect& r) {
    auto& c = ui::canvas();
    auto* buf = static_cast<uint16_t*>(c.getBuffer());
    const int w = c.width(), x1 = std::min(r.x + r.w, w), y1 = std::min<int>(r.y + r.h, c.height());
    for (int y = std::max(r.y, 0); y < y1; ++y) {
      const int dy = y - ui::cy();
      for (int x = std::max(r.x, 0); x < x1; ++x) {
        const int dx = x - ui::cx();
        buf[y * w + x] = ui::dither(ramp_[std::min((dx * dx + dy * dy) >> 8, kRamp - 1)], x, y);
      }
    }
  }

  // Draws the die at visibility v into the screen sprite, over the liquid. Returns the area that changed.
  ui::Rect paintDie(float v) {
    const int a = ball_.answer();
    paintedV_ = v;
    paintedA_ = a;
    const float e = v * v * (3 - 2 * v);
    if (a < 0 || e <= 0) {
      const ui::Rect old = shown_;
      paintLiquid(old);
      shown_ = {};
      return old;
    }
    // The die grows and turns into place while it rises.
    const float size = kDieR * (0.75f + 0.25f * e), turn = (1 - e) * (1 - e) * (a % 2 ? 0.4f : -0.4f);
    int x[3], y[3];
    for (int k = 0; k < 3; ++k) {
      const float t = turn - kPi / 2 + k * 2 * kPi / 3;
      x[k] = ui::cx() + lroundf(size * cosf(t));
      y[k] = ui::cy() + lroundf(size * sinf(t));
    }
    const int left = *std::min_element(x, x + 3), top = *std::min_element(y, y + 3);
    const ui::Rect box{left - 1, top - 1, *std::max_element(x, x + 3) - left + 3,
                       *std::max_element(y, y + 3) - top + 3};
    const ui::Rect r = unite(shown_, box);
    shown_ = box;
    paintLiquid(r);
    auto& c = ui::canvas();
    c.fillTriangle(x[0], y[0], x[1], y[1], x[2], y[2], color(ui::mix(kLiquid, kDie, e)));
    // The text shows when the die is almost at full size, so that it fits into the triangle.
    if (e < 0.8f) return r;
    const uint16_t ink = color(ui::mix(kLiquid, kInk, (e - 0.8f) / 0.2f));
    const char* s = i18n::get(static_cast<StrId>(static_cast<int>(StrId::STR_BALL_FLOOR_IT) + a));
    const char* br = strchr(s, '\n');
    if (!br) {
      ui::text(s, ui::cx(), ui::cy() + kTextDy, &fonts::DejaVu40, ink);
      return r;
    }
    char line[24];
    snprintf(line, sizeof(line), "%.*s", static_cast<int>(br - s), s);
    ui::text(line, ui::cx(), ui::cy() + kTextDy - kLine / 2, &fonts::DejaVu40, ink);
    ui::text(br + 1, ui::cx(), ui::cy() + kTextDy + kLine / 2, &fonts::DejaVu40, ink);
    return r;
  }

  // A failed start stays off until the app opens again, so the log does not fill in each frame.
  void setImu(bool on) {
    if (on == imuOn_ || (on && imuFailed_)) return;
    if (on && !board::imuOn()) {
      imuFailed_ = true;
      return;
    }
    if (!on) board::imuOff();
    imuOn_ = on;
    ball_.settle();
  }

  // Without the patch, the animation draws full frames.
  void allocate() {
    if (patch_.getBuffer()) return;
    patch_.setColorDepth(16);
    patch_.createSprite(kPatch, kPatch);
    if (!patch_.getBuffer()) LOG_ERR(TAG, "Patch alloc failed");
  }

  magicball::Ball ball_{1};
  M5Canvas patch_{&M5.Display};
  ui::Rgb ramp_[kRamp] = {};
  // The area of the die in the screen sprite. w 0 is no die.
  ui::Rect shown_ = {};
  float paintedV_ = -1;
  int paintedA_ = -2, soundAnswer_ = -1;
  bool imuOn_ = false, imuFailed_ = false, hints_ = false;
};

}  // namespace

App& magicBallApp() {
  static MagicBallApp a;
  return a;
}
