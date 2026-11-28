#include <algorithm>
#include <initializer_list>
#include <string>

#include "Ring.h"
#include "test_utils.h"

using namespace ring;

namespace {

constexpr uint32_t kFrameMs = 25;
constexpr int kHolds[] = {0, 2, 4, 6, 9, 14, 32};

// Runs frames without a jump. Returns true when the hero stays alive on the ground for all of them.
bool safeFor(Run r, int frames) {
  for (int i = 0; i < frames; ++i) {
    r.step({}, kFrameMs);
    if (r.dead() || !r.onGround()) return false;
  }
  return true;
}

// Jumps now and holds green for hold frames. Returns false when the hero dies before the landing.
bool jump(Run& r, int hold) {
  for (int i = 0; i < 120; ++i) {
    Controls c;
    c.jump = i == 0;
    c.jumpHeld = i <= hold;
    r.step(c, kFrameMs);
    if (r.dead()) return false;
    if (i > 0 && r.onGround()) return true;
  }
  return false;
}

// True when the hero can get past the next forced jump.
bool viable(Run r, int depth) {
  for (int i = 0; i < 12; ++i) {
    if (!safeFor(r, 3)) {
      if (depth == 0) return true;
      for (const int hold : kHolds) {
        Run next = r;
        if (jump(next, hold) && viable(next, depth - 1)) return true;
      }
      return false;
    }
    r.step({}, kFrameMs);
  }
  return true;
}

// A player that jumps at the last safe moment. Returns the score at the death or at goal.
uint32_t bot(uint32_t seed, uint32_t goal) {
  Run r;
  r.start(seed);
  while (!r.dead() && r.score() < goal) {
    if (safeFor(r, 3)) {
      r.step({}, kFrameMs);
      continue;
    }
    int hold = kHolds[0];
    for (const int h : kHolds) {
      Run next = r;
      if (jump(next, h) && viable(next, 1)) {
        hold = h;
        break;
      }
    }
    jump(r, hold);
  }
  return r.score();
}

float peak(int hold) {
  Run r;
  r.start(1);
  float top = 0;
  for (int i = 0; i < 60; ++i) {
    Controls c;
    c.jump = i == 0;
    c.jumpHeld = i <= hold;
    r.step(c, kFrameMs);
    top = std::max(top, r.height());
  }
  return top;
}

void clear(Run& r) {
  for (int j = 0; j < kCells; ++j) r.slot(j) = {};
}

}  // namespace

int main() {
  TestUtils::TestRunner runner("Ring run");

  Run r;
  r.start(7);
  bool calm = true;
  for (int j = 0; j < 10; ++j) calm = calm && r.slot(j).cell == Cell::Ground && !r.slot(j).coin;
  runner.expectTrue(calm, "the first cells are plain ground");
  runner.expectTrue(r.takeChanged() != 0 && r.takeChanged() == 0, "start marks the slots, a read clears them");
  runner.expectNear(kPi / 2, angle(0), 1e-5, "the run starts at the bottom");
  runner.expectNear(0, angle(kCells / 4.0f), 1e-5, "a quarter lap goes counterclockwise to 3 o'clock");
  runner.expectEq(kCells - 1, slotOf(-1), "a cell behind the start wraps around");

  const float full = peak(60), hop = peak(0);
  runner.expectNear(120, full, 4, "a held jump goes 120 px high");
  runner.expectTrue(hop > 24 && hop < 50, "a short push gives a low hop");

  r.start(7);
  clear(r);
  r.slot(3).cell = r.slot(4).cell = Cell::Gap;
  for (int i = 0; i < 80 && !r.dead(); ++i) r.step({}, kFrameMs);
  runner.expectTrue(r.dead() && r.height() < 0, "the hero drops into a gap");

  r.start(7);
  clear(r);
  for (int j = 1; j < 25; ++j) r.slot(j).coin = true;
  for (int i = 0; i < 100; ++i) {
    Controls c;
    c.jump = c.jumpHeld = true;
    r.step(c, kFrameMs);
  }
  runner.expectTrue(r.coins() >= kDashCost && !r.dead(), "jumps collect the coins above the track");

  while (!r.onGround()) r.step({}, kFrameMs);
  const int coins = r.coins();
  const int k = static_cast<int>(r.pos()) + 1;
  for (int j = k; j < k + 3; ++j) r.slot(slotOf(j)).cell = Cell::Gap;
  Controls dash;
  dash.dash = true;
  const uint8_t events = r.step(dash, kFrameMs);
  runner.expectTrue((events & kDash) && r.coins() == coins - kDashCost, "a dash costs coins");
  for (int i = 0; i < 40; ++i) r.step({}, kFrameMs);
  runner.expectTrue(!r.dead() && r.pos() > k + 3, "a dash passes gaps");

  r.start(7);
  for (int i = 0; i < 4000 && !r.dead(); ++i) r.step({}, kFrameMs);
  runner.expectTrue(r.dead(), "a hero that never jumps dies");

  r.start(7);
  clear(r);
  r.slot(3).cell = r.slot(4).cell = Cell::Gap;
  while (r.onGround()) r.step({}, 5);
  r.step({}, 50);
  Controls late;
  late.jump = late.jumpHeld = true;
  const bool jumped = r.step(late, 5) & kJump;
  for (int i = 0; i < 40; ++i) r.step(late, kFrameMs);
  runner.expectTrue(jumped && !r.dead(), "a jump just after the edge still works");

  r.start(7);
  clear(r);
  for (int j = 1; j < 25; ++j) r.slot(j).coin = true;
  for (int i = 0; i < 100; ++i) r.step(late, kFrameMs);
  while (!r.onGround()) r.step({}, kFrameMs);
  const int gap = static_cast<int>(r.pos()) + 1;
  for (int k = gap; k < gap + 6; ++k) r.slot(slotOf(k)).cell = Cell::Gap;
  r.step(dash, kFrameMs);
  for (int i = 0; i < 60 && !r.dead(); ++i) r.step({}, kFrameMs);
  runner.expectTrue(!r.dead() && r.pos() > gap + 6, "a dash that ends over a gap goes on to the next ground");

  r.start(7);
  clear(r);
  for (int j = 1; j < 25; ++j) r.slot(j).coin = true;
  for (int i = 0; i < 100; ++i) r.step(late, kFrameMs);
  while (!r.onGround()) r.step({}, kFrameMs);
  Controls up;
  up.jump = true;
  r.step(up, kFrameMs);
  r.step({}, kFrameMs);
  const int far = static_cast<int>(r.pos()) + 1;
  for (int k = far; k < far + 12; ++k) r.slot(slotOf(k)).cell = Cell::Gap;
  const float high = r.height();
  r.step(dash, kFrameMs);
  for (int i = 0; i < 80 && !r.dead(); ++i) r.step({}, kFrameMs);
  runner.expectTrue(high > 0 && !r.dead() && r.pos() > far + 12, "a dash in the air that ends over a gap goes on");

  Run still, shaky;
  still.start(7);
  shaky.start(7);
  Controls hand;
  hand.tilt = 0.02f;
  for (int i = 0; i < 40; ++i) {
    still.step({}, kFrameMs);
    shaky.step(hand, kFrameMs);
  }
  runner.expectNear(still.pos(), shaky.pos(), 1e-4, "a small tilt of the hand does not change the speed");

  Progress p;
  runner.expectTrue(p.valid() && p.record(120) && p.best == 120, "a first score is a new best");
  runner.expectFalse(p.record(120), "the same score is not a new best");

  for (const uint32_t seed : {1u, 42u, 2024u}) {
    const uint32_t score = bot(seed, 2500);
    runner.expectTrue(score >= 2500, "a careful player passes 2500 cells, seed " + std::to_string(seed) + ", score " +
                                         std::to_string(score));
  }

  return runner.exitCode();
}
