#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <initializer_list>
#include <set>
#include <string>
#include <tuple>

#include "Gravity.h"
#include "test_utils.h"

using namespace gravity;

namespace {

constexpr uint32_t kFrameMs = 25;
constexpr float kHold = 0.7f;
// The eight tilts of the solver: the axes and the diagonals.
constexpr float kDirs[8][2] = {{0, 1}, {1, 1}, {1, 0}, {1, -1}, {0, -1}, {-1, -1}, {-1, 0}, {-1, 1}};

Controls tilt(int d) {
  Controls c;
  const float n = std::hypot(kDirs[d][0], kDirs[d][1]);
  c.ax = kDirs[d][0] / n * kHold;
  c.ay = kDirs[d][1] / n * kHold;
  return c;
}

// Holds tilt d until the hero rests, dies or exits. Returns false when the hero dies.
bool settle(Game& g, int d) {
  int still = 0;
  for (int i = 0; i < 200 && still < 4; ++i) {
    g.step(tilt(d), kFrameMs);
    if (g.dead()) return false;
    if (g.done()) return true;
    still = g.onGround() && std::hypot(g.vx(), g.vy()) < 1 ? still + 1 : 0;
  }
  return true;
}

// One bit for each star that the hero took.
int taken(const Game& g, const Level& l) {
  int mask = 0, i = 0;
  for (int row = 0; row < kGrid; ++row) {
    for (int col = 0; col < kGrid; ++col) {
      if (l.rows[row][col] == '*') mask |= !g.starLeft(col, row) << i++;
    }
  }
  return mask;
}

struct Result {
  int any = -1, all = -1;
};

// A breadth-first search over the rest positions. A move is a new tilt or a tap. Returns the fewest moves to the exit,
// and to the exit with all stars.
Result solve(const Level& l) {
  using Key = std::tuple<int, int, bool, int, int>;
  struct Node {
    Game g;
    int d, moves;
  };
  Result r;
  std::set<Key> seen;
  std::deque<Node> queue;
  Game start;
  start.start(l);
  queue.push_back({start, 0, 0});
  while (!queue.empty() && r.all < 0) {
    const Node n = queue.front();
    queue.pop_front();
    for (int a = 0; a < 9; ++a) {
      Game g = n.g;
      const int d = a < 8 ? a : n.d;
      if (a == 8) {
        Controls c = tilt(d);
        c.toggle = true;
        if (g.step(c, kFrameMs) & kBlocked) continue;
      }
      if (!settle(g, d)) continue;
      if (g.done()) {
        if (r.any < 0) r.any = n.moves + 1;
        if (g.stars() == kStars) r.all = n.moves + 1;
        continue;
      }
      const Key k = {static_cast<int>(g.x() / 2), static_cast<int>(g.y() / 2), g.switched(), taken(g, l), d};
      if (seen.insert(k).second) queue.push_back({g, d, n.moves + 1});
    }
  }
  return r;
}

bool visible(int col, int row) {
  for (const int x : {col * kTile, (col + 1) * kTile}) {
    for (const int y : {row * kTile, (row + 1) * kTile}) {
      if (std::hypot(x - 234.0, y - 234.0) > 233) return false;
    }
  }
  return true;
}

// The exit is just above the spikes.
const Level kTrap = {{
    "##################",
    "#####........#####",
    "####..........####",
    "###............###",
    "##..............##",
    "#................#",
    "#..........S.....#",
    "#................#",
    "#.......E........#",
    "#.......^^.......#",
    "#................#",
    "#................#",
    "#................#",
    "##..............##",
    "###............###",
    "####..........####",
    "#####........#####",
    "##################",
}};

const Level kBox = {{
    "##################",
    "#................#",
    "#................#",
    "#................#",
    "#................#",
    "#................#",
    "#................#",
    "#................#",
    "#.........S......#",
    "#................#",
    "#................#",
    "#........aaa.....#",
    "#.........b......#",
    "#................#",
    "#................#",
    "#...*............#",
    "#^..............E#",
    "##################",
}};

}  // namespace

int main() {
  TestUtils::TestRunner runner("Gravity maze");

  Game g;
  g.start(kBox);
  for (int i = 0; i < 80; ++i) g.step(tilt(0), kFrameMs);
  runner.expectTrue(g.onGround(), "the hero falls down and lands");
  runner.expectNear(11 * kTile - kHalf, g.y(), 0.1, "the blocks stop the fall");
  runner.expectNear(0, g.upX(), 1e-4, "up points away from gravity");
  runner.expectNear(-1, g.upY(), 1e-4, "up points to the top");

  Controls c;
  c.ay = kHold;
  c.ax = 0.03f;
  const float x0 = g.x();
  for (int i = 0; i < 40; ++i) g.step(c, kFrameMs);
  runner.expectNear(x0, g.x(), 1, "a small slope does not move the hero");

  const float ground = g.y();
  float top = ground;
  c.ax = 0;
  c.jump = c.jumpHeld = true;
  for (int i = 0; i < 30; ++i) {
    g.step(c, kFrameMs);
    c.jump = false;
    top = std::min(top, g.y());
  }
  runner.expectNear(73, ground - top, 3, "a held jump goes 73 px high");

  // A fast landing gives kLand, also when the last step before the ground stops far above it.
  int silent = 0;
  for (int hold = 0; hold < 12; ++hold) {
    Game h;
    h.start(kBox);
    settle(h, 0);
    Controls j = tilt(0);
    j.jump = true;
    uint8_t e = 0;
    for (int i = 0; i < 60 && !(i > 2 && h.onGround()); ++i) {
      j.jumpHeld = i < hold;
      e |= h.step(j, kFrameMs);
      j.jump = false;
    }
    silent += !(e & kLand);
  }
  runner.expectEq(0, silent, "each landing after a jump gives kLand");

  c = tilt(0);
  c.toggle = true;
  runner.expectTrue(g.step(c, kFrameMs) & kToggle, "a tap swaps the blocks");
  runner.expectTrue(g.switched(), "the second blocks are solid now");
  for (int i = 0; i < 80; ++i) g.step(tilt(0), kFrameMs);
  runner.expectNear(12 * kTile - kHalf, g.y(), 0.1, "the hero falls through the open blocks onto the second ones");
  runner.expectTrue((g.step(c, kFrameMs) & kBlocked) && g.switched(), "a tap cannot close a block around the hero");

  g.start(kBox);
  settle(g, 0);
  c = {};
  c.ax = 0.35f;
  c.ay = kHold;
  for (int i = 0; i < 200 && g.onGround(); ++i) g.step(c, 5);
  g.step(c, 50);
  c.jump = c.jumpHeld = true;
  runner.expectTrue(!g.onGround() && (g.step(c, 5) & kJump), "a jump just after the edge of the blocks still works");

  g.start(kBox);
  settle(g, 2);
  runner.expectTrue(g.onGround() && g.x() > 15 * kTile, "a tilt to the right makes the right wall the ground");
  runner.expectNear(-1, g.upX(), 1e-4, "up points to the left");

  g.start(kBox);
  runner.expectFalse(settle(g, 7), "spikes stop the hero");

  // At this tilt, one step of the hero touches the spikes and reaches the exit.
  g.start(kTrap);
  c = {};
  c.ax = 0.7f * std::sin(313.2f * 3.14159f / 180);
  c.ay = 0.7f * std::cos(313.2f * 3.14159f / 180);
  for (int i = 0; i < 200 && !g.dead() && !g.done(); ++i) g.step(c, kFrameMs);
  runner.expectTrue(g.dead() && !g.done(), "a hero that touches spikes and the exit dies and does not win");

  // Only the rise of a jump ends early when green is up. A fall against new gravity does not.
  Game up, held;
  for (Game* h : {&up, &held}) {
    h->start(kBox);
    for (int i = 0; i < 6; ++i) h->step(tilt(0), kFrameMs);
    c = tilt(4);
    c.jumpHeld = h == &held;
    for (int i = 0; i < 4; ++i) h->step(c, kFrameMs);
  }
  runner.expectNear(held.y(), up.y(), 1e-3, "green does not change a fall after the gravity turns");
  g.start(kBox);
  const bool won = settle(g, 2) && settle(g, 0) && g.done();
  runner.expectTrue(won && g.stars() == 0, "the exit ends the level");

  const bool print = std::getenv("GRAVITY_BOT") != nullptr;
  for (int i = 0; i < kLevels; ++i) {
    const Level& l = level(i);
    const std::string name = "level " + std::to_string(i + 1);
    int starts = 0, stars = 0, exits = 0;
    bool shape = true, round = true;
    for (int row = 0; row < kGrid; ++row) {
      shape = shape && std::strlen(l.rows[row]) == kGrid;
      for (int col = 0; shape && col < kGrid; ++col) {
        const char t = l.rows[row][col];
        starts += t == 'S';
        stars += t == '*';
        exits += t == 'E';
        shape = shape && std::strchr("#.S^*Eab", t);
        round = round && (t == '#' || visible(col, row));
      }
    }
    runner.expectTrue(shape, name + " has 18 rows of 18 known tiles");
    runner.expectTrue(starts == 1 && stars == kStars && exits >= 1, name + " has one start, three stars and an exit");
    runner.expectTrue(round, name + " has walls outside the round screen");
    const Result r = solve(l);
    if (print) std::printf("%s: exit in %d moves, all stars in %d moves\n", name.c_str(), r.any, r.all);
    runner.expectTrue(r.all > 0, name + " has a way to the exit with all stars");
  }

  Progress p;
  runner.expectTrue(p.valid() && p.selectable() == 1, "a new save opens the first level");
  runner.expectTrue(p.record(0, 2) && p.unlocked == 2 && p.best[0] == 2, "a finish opens the next level");
  runner.expectFalse(p.record(0, 1), "fewer stars are not a new best");
  runner.expectTrue(p.record(0, 3) && p.best[0] == 3, "more stars are a new best");
  p.best[1] = 4;
  runner.expectFalse(p.valid(), "a save with more than three stars is not valid");

  return runner.exitCode();
}
