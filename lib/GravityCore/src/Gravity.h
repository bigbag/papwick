#pragma once

#include <algorithm>
#include <cstdint>

// Gravity maze without hardware: the levels, the hero physics and the progress.
// A level is a grid of kGrid x kGrid tiles of kTile px. Pixel (0, 0) is the top left corner of the screen.
// The tilt of the device gives the direction of gravity, so the hero falls to the low side of the screen.
namespace gravity {

constexpr int kTile = 26, kGrid = 18, kSize = kTile * kGrid;
constexpr int kLevels = 24;
// The save holds this many levels. Then more levels later keep the saved progress.
constexpr int kMaxLevels = 40;
static_assert(kLevels <= kMaxLevels, "the save holds all levels");
constexpr int kStars = 3;
// The hero is a square of 2 * kHalf px.
constexpr float kHalf = 8;

// '#' wall, '.' empty, 'S' start, '^' spikes, '*' star, 'E' exit,
// 'a' a block that is solid until the first tap, 'b' a block that is solid after the first tap.
struct Level {
  const char* rows[kGrid];
};

enum class Tile : uint8_t { Empty, Wall, Spike, Star, Exit, BlockA, BlockB };

const Level& level(int index);
// A tile outside the grid is a wall.
Tile tile(const Level& l, int col, int row);

// The bits that step() returns.
enum Event : uint8_t { kJump = 1, kLand = 2, kStar = 4, kDead = 8, kExit = 16, kToggle = 32, kBlocked = 64 };

struct Controls {
  // The green button went down in this period.
  bool jump = false;
  // The green button is down now. A release during the rise ends the jump early.
  bool jumpHeld = false;
  // A tap swaps the solid blocks.
  bool toggle = false;
  // The tilt in g along the screen axes, x to the right and y down.
  float ax = 0, ay = 0;
};

class Game {
 public:
  void start(const Level& l);
  // Returns the Event bits of the period.
  uint8_t step(const Controls& c, uint32_t ms);
  // The center of the hero.
  float x() const { return x_; }
  float y() const { return y_; }
  float vx() const { return vx_; }
  float vy() const { return vy_; }
  // The unit vector against gravity. It keeps its last value while the device lies flat.
  float upX() const { return upX_; }
  float upY() const { return upY_; }
  // 1 when the hero moves 90 degrees clockwise from up, else -1.
  int facing() const { return facing_; }
  bool onGround() const { return onGround_; }
  bool switched() const { return switched_; }
  bool solid(int col, int row) const;
  // True while the star at the tile is in the level.
  bool starLeft(int col, int row) const;
  int stars() const;
  bool dead() const { return dead_; }
  bool done() const { return done_; }

 private:
  void tick(const Controls& c, float dt, uint8_t& events);
  bool hits(float x, float y) const;
  bool touches(Tile t, float inset) const;
  void move(float dx, float dy);
  void collect(uint8_t& events);

  const Level* level_ = nullptr;
  int starCol_[kStars] = {}, starRow_[kStars] = {}, starCount_ = 0;
  uint8_t taken_ = 0;
  float x_ = 0, y_ = 0, vx_ = 0, vy_ = 0, upX_ = 0, upY_ = -1;
  int facing_ = 1;
  uint32_t jumpBufferMs_ = 0, coyoteMs_ = 0;
  // The hero goes up from a jump. Only this rise ends early when green is up.
  bool rising_ = false;
  bool onGround_ = false, switched_ = false, dead_ = false, done_ = false;
};

// The app saves this struct in NVS.
struct Progress {
  uint8_t version = 1;
  // The count of open levels. After the last level it is kLevels + 1, so a level that a later version adds is open.
  uint8_t unlocked = 1;
  // The most stars of each finished level. Level i is finished when unlocked > i + 1.
  uint8_t best[kMaxLevels] = {};

  bool valid() const;
  int selectable() const { return std::min<int>(unlocked, kLevels); }
  // Saves the stars and opens the next level. Returns true for a new best.
  bool record(int index, int stars);
};

}  // namespace gravity
