#include "Gravity.h"

#include <cmath>

namespace gravity {

namespace {

constexpr float kG = 1200, kCutGravity = 3, kJumpV = 420, kMaxV = 420;
// A tilt of kFullTilt g or more gives the full gravity.
constexpr float kFullTilt = 0.5f;
// On the ground, the speed along the ground falls by kFriction each second. A slope under kStick of the full gravity
// does not move the hero: then the speed falls by kStickDamp each second.
constexpr float kFriction = 4, kStick = 0.15f, kStickDamp = 20;
// A landing faster than this gives Event kLand.
constexpr float kLandV = 150;
constexpr float kSpikeInset = 4, kStarReach = 12, kExitReach = kTile / 2;
// A push of green just before a landing, or just after a step off an edge, still jumps.
constexpr uint32_t kSubStepMs = 5, kMaxStepMs = 100, kJumpBufferMs = 120, kCoyoteMs = 80;

int cellOf(float px) { return static_cast<int>(std::floor(px / kTile)); }

}  // namespace

Tile tile(const Level& l, int col, int row) {
  if (col < 0 || row < 0 || col >= kGrid || row >= kGrid) return Tile::Wall;
  switch (l.rows[row][col]) {
    case '#':
      return Tile::Wall;
    case '^':
      return Tile::Spike;
    case '*':
      return Tile::Star;
    case 'E':
      return Tile::Exit;
    case 'a':
      return Tile::BlockA;
    case 'b':
      return Tile::BlockB;
    default:
      return Tile::Empty;
  }
}

void Game::start(const Level& l) {
  *this = Game();
  level_ = &l;
  for (int row = 0; row < kGrid; ++row) {
    for (int col = 0; col < kGrid; ++col) {
      const char c = level_->rows[row][col];
      if (c == 'S') {
        x_ = (col + 0.5f) * kTile;
        y_ = (row + 0.5f) * kTile;
      } else if (c == '*' && starCount_ < kStars) {
        starCol_[starCount_] = col;
        starRow_[starCount_++] = row;
      }
    }
  }
}

bool Game::solid(int col, int row) const {
  const Tile t = tile(*level_, col, row);
  return t == Tile::Wall || (t == Tile::BlockA && !switched_) || (t == Tile::BlockB && switched_);
}

bool Game::starLeft(int col, int row) const {
  for (int i = 0; i < starCount_; ++i) {
    if (starCol_[i] == col && starRow_[i] == row) return !(taken_ >> i & 1);
  }
  return false;
}

int Game::stars() const {
  int n = 0;
  for (int i = 0; i < starCount_; ++i) n += taken_ >> i & 1;
  return n;
}

// True when the hero box at (x, y) overlaps a solid tile.
bool Game::hits(float x, float y) const {
  for (int row = cellOf(y - kHalf); row <= cellOf(y + kHalf - 0.01f); ++row) {
    for (int col = cellOf(x - kHalf); col <= cellOf(x + kHalf - 0.01f); ++col) {
      if (solid(col, row)) return true;
    }
  }
  return false;
}

// True when the hero box, smaller by inset on each side, overlaps a tile of type t.
bool Game::touches(Tile t, float inset) const {
  const float h = kHalf - inset;
  for (int row = cellOf(y_ - h); row <= cellOf(y_ + h - 0.01f); ++row) {
    for (int col = cellOf(x_ - h); col <= cellOf(x_ + h - 0.01f); ++col) {
      if (tile(*level_, col, row) == t) return true;
    }
  }
  return false;
}

// Moves along one axis and stops at the first solid tile.
void Game::move(float dx, float dy) {
  if (!hits(x_ + dx, y_ + dy)) {
    x_ += dx;
    y_ += dy;
    return;
  }
  if (dx > 0) x_ = cellOf(x_ + kHalf + dx - 0.01f) * kTile - kHalf - 0.001f;
  if (dx < 0) x_ = (cellOf(x_ - kHalf + dx) + 1) * kTile + kHalf;
  if (dy > 0) y_ = cellOf(y_ + kHalf + dy - 0.01f) * kTile - kHalf - 0.001f;
  if (dy < 0) y_ = (cellOf(y_ - kHalf + dy) + 1) * kTile + kHalf;
  if (dx) vx_ = 0;
  if (dy) vy_ = 0;
}

void Game::collect(uint8_t& events) {
  for (int i = 0; i < starCount_; ++i) {
    if (taken_ >> i & 1) continue;
    const float sx = (starCol_[i] + 0.5f) * kTile, sy = (starRow_[i] + 0.5f) * kTile;
    if (std::fabs(sx - x_) < kStarReach && std::fabs(sy - y_) < kStarReach) {
      taken_ |= 1 << i;
      events |= kStar;
    }
  }
}

uint8_t Game::step(const Controls& c, uint32_t ms) {
  if (dead_ || done_) return 0;
  uint8_t events = 0;
  if (c.jump) jumpBufferMs_ = kJumpBufferMs;
  if (c.toggle) {
    switched_ = !switched_;
    const bool stuck = hits(x_, y_);
    if (stuck) switched_ = !switched_;
    events |= stuck ? kBlocked : kToggle;
  }
  for (uint32_t t = std::min(ms, kMaxStepMs); t > 0 && !dead_ && !done_;) {
    const uint32_t dtMs = std::min(t, kSubStepMs);
    t -= dtMs;
    tick(c, dtMs / 1000.0f, events);
    jumpBufferMs_ = jumpBufferMs_ > dtMs ? jumpBufferMs_ - dtMs : 0;
    coyoteMs_ = coyoteMs_ > dtMs ? coyoteMs_ - dtMs : 0;
  }
  return events;
}

void Game::tick(const Controls& c, float dt, uint8_t& events) {
  const float tilt = std::hypot(c.ax, c.ay);
  const float k = kG / std::max(tilt, kFullTilt);
  float gx = c.ax * k, gy = c.ay * k;
  const float g = std::hypot(gx, gy);
  if (g > 0.1f * kG) {
    upX_ = -gx / g;
    upY_ = -gy / g;
  }
  // The ground is on the side of the stronger gravity axis.
  const bool vertical = std::fabs(gy) >= std::fabs(gx);
  const float sx = vertical ? 0 : (gx > 0 ? 1 : -1), sy = vertical ? (gy > 0 ? 1 : -1) : 0;
  onGround_ = g > 0.05f * kG && hits(x_ + sx * 0.5f, y_ + sy * 0.5f);
  if (onGround_) coyoteMs_ = kCoyoteMs;
  if ((onGround_ || coyoteMs_) && jumpBufferMs_) {
    jumpBufferMs_ = coyoteMs_ = 0;
    onGround_ = false;
    if (vertical) vy_ = -sy * kJumpV;
    if (!vertical) vx_ = -sx * kJumpV;
    rising_ = true;
    events |= kJump;
  }
  rising_ = rising_ && !onGround_ && vx_ * gx + vy_ * gy < 0;
  if (rising_ && !c.jumpHeld) {
    gx *= kCutGravity;
    gy *= kCutGravity;
  }
  if (onGround_) {
    // Friction holds the hero on a small slope, so the gravity along the ground does not count.
    float& pull = vertical ? gx : gy;
    float& along = vertical ? vx_ : vy_;
    const bool stick = std::fabs(pull) < kStick * kG;
    if (stick) pull = 0;
    along *= std::max(0.0f, 1 - (stick ? kStickDamp : kFriction) * dt);
  }
  vx_ += gx * dt;
  vy_ += gy * dt;
  const float v = std::hypot(vx_, vy_);
  if (v > kMaxV) {
    vx_ *= kMaxV / v;
    vy_ *= kMaxV / v;
  }
  // The speed to the ground before the ground stops the hero.
  const float fall = vertical ? vy_ * sy : vx_ * sx;
  move(vx_ * dt, 0);
  move(0, vy_ * dt);
  if (fall > kLandV && (vertical ? vy_ : vx_) == 0) events |= kLand;
  const float forward = -upY_ * vx_ + upX_ * vy_;
  if (std::fabs(forward) > 5) facing_ = forward > 0 ? 1 : -1;
  collect(events);
  if (touches(Tile::Spike, kSpikeInset)) {
    dead_ = true;
    events |= kDead;
    return;
  }
  for (int row = cellOf(y_ - kHalf); row <= cellOf(y_ + kHalf); ++row) {
    for (int col = cellOf(x_ - kHalf); col <= cellOf(x_ + kHalf); ++col) {
      if (tile(*level_, col, row) != Tile::Exit) continue;
      if (std::fabs((col + 0.5f) * kTile - x_) < kExitReach && std::fabs((row + 0.5f) * kTile - y_) < kExitReach) {
        done_ = true;
        events |= kExit;
      }
    }
  }
}

bool Progress::valid() const {
  if (version != 1 || unlocked < 1 || unlocked > kMaxLevels + 1) return false;
  for (const uint8_t b : best) {
    if (b > kStars) return false;
  }
  return true;
}

bool Progress::record(int index, int stars) {
  if (index < 0 || index >= kLevels) return false;
  const bool better = unlocked <= index + 1 || stars > best[index];
  best[index] = static_cast<uint8_t>(std::max<int>(best[index], stars));
  unlocked = static_cast<uint8_t>(std::max(unlocked, static_cast<uint8_t>(index + 2)));
  return better;
}

}  // namespace gravity
