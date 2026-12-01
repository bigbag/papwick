#include <vector>

#include "Hero.h"
#include "Pixel.h"
#include "test_utils.h"

namespace {

constexpr uint16_t kClear = 0x1234, kInk = 0xBEEF;

// A buffer of w x h pixels with one guard pixel on each side.
struct Guarded {
  std::vector<uint16_t> mem;
  int w, h;
  Guarded(int w, int h) : mem(w * h + 2, kClear), w(w), h(h) {}
  ui::Target target(int x0, int y0) { return {mem.data() + 1, w, h, x0, y0}; }
  uint16_t at(int x, int y) const { return mem[1 + y * w + x]; }
  bool guardsClear() const { return mem.front() == kClear && mem.back() == kClear; }
};

}  // namespace

int main() {
  TestUtils::TestRunner runner("Pixel art");
  runner.expectEq(0x00F8u, static_cast<unsigned>(ui::raw({255, 0, 0})), "red is byte swapped");

  // A patch at an odd screen position cuts an art pixel in half.
  Guarded patch(5, 5);
  const ui::Target t = patch.target(3, 3);
  ui::dot(t, 1, 1, kInk);
  runner.expectEq(kInk, patch.at(0, 0), "the right half of art pixel 1 is at the patch corner");
  runner.expectEq(kClear, patch.at(1, 0), "art pixel 1 ends at screen pixel 3");
  ui::dot(t, 3, 3, kInk);
  runner.expectEq(kInk, patch.at(4, 4), "art pixel 3 ends at the last patch pixel");
  ui::dot(t, -1, 9, kInk);
  ui::dot(t, 100, -100, kInk);
  runner.expectTrue(patch.guardsClear(), "art pixels outside the patch do not write");

  int count = 0;
  ui::eachArt(t, 0, 0, 100, 100, [&](int, int) { ++count; });
  runner.expectEq(9, count, "a 5 x 5 patch at (3, 3) touches 3 x 3 art pixels");
  count = 0;
  ui::eachArt(t, 3, 3, 0, 5, [&](int, int) { ++count; });
  ui::eachArt(t, 3, 3, 5, 0, [&](int, int) { ++count; });
  runner.expectEq(0, count, "an empty area has no art pixels");

  Guarded area(8, 8);
  for (uint16_t& v : area.mem) v = ui::raw({255, 255, 255});
  ui::dim(area.target(0, 0), 0, 0, 8, 8);
  runner.expectEq(ui::raw({56, 60, 56}), area.at(3, 3), "dim keeps a quarter of each color");
  runner.expectEq(ui::raw({255, 255, 255}), area.at(7, 0), "dim keeps the corners");
  Guarded cut(5, 5);
  for (uint16_t& v : cut.mem) v = ui::raw({255, 255, 255});
  ui::dim(cut.target(3, 3), 0, 0, 8, 8);
  runner.expectEq(ui::raw({56, 60, 56}), cut.at(0, 0), "dim also darkens an art pixel that the target cuts");

  Guarded small(6, 6);
  for (int x = -40; x <= 40; x += 7) {
    ui::hero(small.target(0, 0), x, x / 2, 0.6f, -0.8f, 1, false, 11);
    ui::hero(small.target(0, 0), x, -x, -1, 0, -1, true, 9);
  }
  runner.expectTrue(small.guardsClear(), "a hero across the edges does not write outside the target");
  // Each 4 x 4 block of the dither has the exact color on average.
  for (ui::Rgb c : {ui::Rgb{8, 10, 42}, ui::Rgb{0, 0, 4}, ui::Rgb{3, 61, 247}}) {
    int r = 0, g = 0, b = 0;
    for (int y = 0; y < 4; ++y) {
      for (int x = 0; x < 4; ++x) {
        const uint16_t raw = ui::dither(c, x + 8, y + 4);
        const int v = (raw << 8 | raw >> 8) & 0xFFFF;
        r += (v >> 11) * 8;
        g += (v >> 5 & 63) * 4;
        b += (v & 31) * 8;
      }
    }
    runner.expectTrue(r == c.r * 16 && g == c.g * 16 && b == c.b * 16, "the dither average is the color");
  }
  bool flat = true;
  for (int i = 0; i < 16; ++i) flat = flat && ui::dither({16, 8, 40}, i % 4, i / 4) == ui::raw({16, 8, 40});
  runner.expectTrue(flat, "a color on a 565 step has no dither");
  runner.expectEq(0xFFFFu, static_cast<unsigned>(ui::dither({255, 255, 255}, 3, 3)), "white does not overflow");

  return runner.exitCode();
}
