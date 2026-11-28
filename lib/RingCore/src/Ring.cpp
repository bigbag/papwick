#include "Ring.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace ring {

namespace {

constexpr float kStartSpeed = 5, kMaxSpeed = 9, kRampCells = 1800;
constexpr float kJumpV = 600, kGravity = 1500, kCutGravity = 3;
constexpr float kTiltGain = 1.5f, kSlowest = 0.6f, kFastest = 1.5f, kDashSpeed = 1.6f;
// A hero below kLip over a gap cannot land again. Below kDropH the hero is lost.
constexpr float kLip = 4, kDropH = 16;
// A landing faster than this gives Event kLand. A step off an edge does not.
constexpr float kLandV = 150;
// A push of green just before a landing, or just after a step off an edge, still jumps.
constexpr uint32_t kSubStepMs = 5, kMaxStepMs = 100, kJumpBufferMs = 120, kCoyoteMs = 80;
// A hand cannot hold the device still, so a tilt below kDeadZone g does not change the speed.
constexpr float kDeadZone = 0.03f;
constexpr int kStartCells = 10;

struct Pattern {
  int tier;
  // '.' ground, 'o' ground with a coin, '_' gap, 'u' gap with a coin.
  const char* cells;
};

// The tier of a pattern opens after 150 cells for each tier.
constexpr Pattern kPatterns[] = {
    {0, "__"},  {0, "o.o.o"},   {0, "_u"},      {1, "___"}, {1, "__..__"},   {1, "o__o"},
    {2, "_u_"}, {2, "___..__"}, {2, "__..___"}, {3, "u__"}, {3, "___..___"}, {3, "__..__..__"},
};
constexpr int kTierCells = 150;

}  // namespace

float angle(float pos) { return kPi / 2 - pos * 2 * kPi / kCells; }

int slotOf(int k) { return (k % kCells + kCells) % kCells; }

void Run::start(uint32_t seed) {
  *this = Run();
  seed_ = seed ? seed : 1;
  generated_ = kStartCells;
  generate();
  changed_ = ~0ull;
}

float Run::baseSpeed() const { return kStartSpeed + (kMaxSpeed - kStartSpeed) * std::min(1.0f, pos_ / kRampCells); }

uint64_t Run::takeChanged() {
  const uint64_t c = changed_;
  changed_ = 0;
  return c;
}

uint32_t Run::random() {
  seed_ ^= seed_ << 13;
  seed_ ^= seed_ >> 17;
  seed_ ^= seed_ << 5;
  return seed_;
}

char Run::nextCell() {
  if (*pattern_) return *pattern_++;
  // A faster hero needs a longer run-up and landing.
  if (!safe_) safe_ = 2 + static_cast<int>(random() % 3 + baseSpeed() / 3);
  if (!--safe_) {
    const int tier = static_cast<int>(pos_) / kTierCells;
    int count = 0;
    for (const Pattern& p : kPatterns) count += p.tier <= tier;
    int pick = static_cast<int>(random() % count);
    for (const Pattern& p : kPatterns) {
      if (p.tier <= tier && pick-- == 0) pattern_ = p.cells;
    }
  }
  return random() % 6 ? '.' : 'o';
}

void Run::generate() {
  for (const int last = static_cast<int>(pos_) + kAhead; generated_ <= last; ++generated_) {
    const char c = nextCell();
    Slot s;
    s.cell = c == '_' || c == 'u' ? Cell::Gap : Cell::Ground;
    s.coin = c == 'o' || c == 'u';
    const int j = slotOf(generated_);
    slots_[j] = s;
    changed_ |= 1ull << j;
  }
}

bool Run::supported() const {
  for (const float f : {-kFeet, kFeet}) {
    const int k = static_cast<int>(std::floor(pos_ + f / kCellPx));
    if (slots_[slotOf(k)].cell != Cell::Gap) return true;
  }
  return false;
}

void Run::collect(uint8_t& events) {
  const int center = static_cast<int>(std::floor(pos_));
  for (int k = center - 1; k <= center + 1; ++k) {
    Slot& s = slots_[slotOf(k)];
    if (!s.coin) continue;
    const float dx = std::fabs((k + 0.5f) - pos_) * kCellPx;
    if (dx < kCoinR + kFeet && kCoinH + kCoinR > h_ && kCoinH - kCoinR < h_ + kHeroH) {
      s.coin = false;
      ++coins_;
      changed_ |= 1ull << slotOf(k);
      events |= kCoin;
    }
  }
}

uint8_t Run::step(const Controls& c, uint32_t ms) {
  if (dead_) return 0;
  uint8_t events = 0;
  if (c.jump) jumpBufferMs_ = kJumpBufferMs;
  if (c.dash && !dashMs_ && coins_ >= kDashCost) {
    coins_ -= kDashCost;
    dashMs_ = kDashMs;
    vh_ = 0;
    events |= kDash;
  }
  for (uint32_t t = std::min(ms, kMaxStepMs); t > 0 && !dead_;) {
    const uint32_t dtMs = std::min(t, kSubStepMs);
    const bool dashed = dashMs_ > 0;
    t -= dtMs;
    tick(c, dtMs / 1000.0f, events);
    jumpBufferMs_ = jumpBufferMs_ > dtMs ? jumpBufferMs_ - dtMs : 0;
    coyoteMs_ = coyoteMs_ > dtMs ? coyoteMs_ - dtMs : 0;
    if (dashMs_) dashMs_ = dashMs_ > dtMs ? dashMs_ - dtMs : 0;
    // A dash over a gap goes on to the next ground.
    if (!dashMs_ && dashed && !supported()) dashMs_ = dtMs;
  }
  return events;
}

void Run::tick(const Controls& c, float dt, uint8_t& events) {
  const bool dashing = dashMs_ > 0;
  const float tilt = std::fabs(c.tilt) < kDeadZone ? 0 : c.tilt - std::copysign(kDeadZone, c.tilt);
  const float factor = dashing ? kDashSpeed : std::clamp(1 + kTiltGain * tilt, kSlowest, kFastest);
  pos_ += baseSpeed() * factor * dt;
  generate();
  if ((onGround_ || coyoteMs_) && jumpBufferMs_ && !dashing) {
    jumpBufferMs_ = coyoteMs_ = 0;
    onGround_ = falling_ = false;
    vh_ = kJumpV;
    events |= kJump;
  }
  if (onGround_ && !dashing && !supported()) {
    onGround_ = false;
    coyoteMs_ = kCoyoteMs;
  }
  if (!onGround_ && !dashing) {
    vh_ -= kGravity * (vh_ > 0 && !c.jumpHeld ? kCutGravity : 1) * dt;
    h_ += vh_ * dt;
    if (h_ <= 0 && !falling_ && supported()) {
      if (vh_ < -kLandV) events |= kLand;
      h_ = vh_ = 0;
      onGround_ = true;
    } else if (h_ < -kLip) {
      falling_ = true;
    }
  }
  collect(events);
  if (!dashing && h_ < -kDropH) {
    dead_ = true;
    events |= kDead;
  }
}

}  // namespace ring
