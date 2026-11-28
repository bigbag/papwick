#pragma once

#include <cstdint>

// Ring run without hardware: the endless track on the inner edge of the round screen, the hero physics and the score.
// The track is a ring of kCells cells. The hero runs counterclockwise and starts at the bottom. The kAhead cells in
// front of the hero show the next part of the track. The other cells show the track behind the hero.
// A length along the track is in cells. A height is in screen pixels from the ground to the screen center.
namespace ring {

constexpr int kCells = 60;
constexpr int kAhead = 40;
constexpr float kPi = 3.14159265f;
constexpr float kGroundR = 196;
constexpr float kCellPx = 2 * kPi * kGroundR / kCells;
// The feet of the hero are kFeet px from the center line of the hero.
constexpr float kFeet = 6, kHeroH = 30;
constexpr float kCoinH = 64, kCoinR = 7;
constexpr int kDashCost = 5;
constexpr uint32_t kDashMs = 350;

enum class Cell : uint8_t { Ground, Gap };

struct Slot {
  Cell cell = Cell::Ground;
  bool coin = false;
};

// The bits that step() returns.
enum Event : uint8_t { kJump = 1, kLand = 2, kCoin = 4, kDash = 8, kDead = 16 };

struct Controls {
  // The green button went down in this period.
  bool jump = false;
  // The green button is down now. A release during the rise ends the jump early.
  bool jumpHeld = false;
  bool dash = false;
  // The tilt along the run direction in g. A positive tilt runs downhill, so the hero runs faster. The app subtracts
  // the tilt at the start of the run.
  float tilt = 0;
};

// The screen angle of a track position: 0 is 3 o'clock, and the angle grows clockwise.
float angle(float pos);
// The ring index of cell k.
int slotOf(int k);

class Run {
 public:
  void start(uint32_t seed);
  // Returns the Event bits of the period.
  uint8_t step(const Controls& c, uint32_t ms);
  // The center line of the hero.
  float pos() const { return pos_; }
  float height() const { return h_; }
  bool onGround() const { return onGround_; }
  bool dashing() const { return dashMs_ > 0; }
  bool dead() const { return dead_; }
  uint32_t score() const { return static_cast<uint32_t>(pos_); }
  int coins() const { return coins_; }
  // The run speed before the tilt and the dash, in cells per second. It grows with the distance.
  float baseSpeed() const;
  // The cell that ring slot j shows.
  const Slot& slot(int j) const { return slots_[j]; }
  Slot& slot(int j) { return slots_[j]; }
  // The ring slots that changed since the last call, one bit for each slot.
  uint64_t takeChanged();

 private:
  void tick(const Controls& c, float dt, uint8_t& events);
  void generate();
  char nextCell();
  uint32_t random();
  bool supported() const;
  void collect(uint8_t& events);

  Slot slots_[kCells];
  float pos_ = 0, h_ = 0, vh_ = 0;
  int generated_ = 0, coins_ = 0, safe_ = 0;
  uint32_t seed_ = 1, dashMs_ = 0, jumpBufferMs_ = 0, coyoteMs_ = 0;
  uint64_t changed_ = 0;
  bool onGround_ = true, falling_ = false, dead_ = false;
  const char* pattern_ = "";
};

// The app saves this struct in NVS.
struct Progress {
  uint8_t version = 1;
  uint32_t best = 0;

  bool valid() const { return version == 1; }
  // Saves the score when it is a new best. Returns true for a new best.
  bool record(uint32_t score) {
    if (score <= best) return false;
    best = score;
    return true;
  }
};

}  // namespace ring
