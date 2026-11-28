#include "Hero.h"

#include <cmath>
#include <cstdlib>
#include <initializer_list>

namespace ui {

void hero(const Target& t, float x, float y, float upX, float upY, int facing, bool hurt, int size) {
  const uint16_t ink = raw({25, 35, 41}), white = raw({255, 255, 255}), shine = raw({170, 222, 210});
  const uint16_t body = hurt ? raw({201, 78, 89}) : raw({44, 143, 134});
  const uint16_t shade = hurt ? raw({142, 53, 64}) : raw({29, 98, 92});
  const float r = size / 2.0f;
  // The top left art pixel, so that the ball moves in whole art pixels.
  const int left = static_cast<int>(std::lround(x / kArt - r)), top = static_cast<int>(std::lround(y / kArt - r));
  // The light comes from the top left of the screen, so the ball does not turn.
  for (int j = 0; j < size; ++j) {
    for (int i = 0; i < size; ++i) {
      const float dx = i + 0.5f - r, dy = j + 0.5f - r, d = std::hypot(dx, dy);
      if (d > r) continue;
      const bool lit = std::hypot(dx + 0.45f * r, dy + 0.45f * r) < 0.8f;
      dot(t, left + i, top + j, d > r - 1 ? ink : lit ? shine : dx + dy > 0.6f * r ? shade : body);
    }
  }
  // The eyes move one art pixel to the look direction: forward and a bit up. The pupils are on that side.
  const float lx = -upY * facing + 0.4f * upX, ly = upX * facing + 0.4f * upY;
  const int sx = static_cast<int>(std::lround(lx)), sy = static_cast<int>(std::lround(ly));
  const bool across = std::abs(lx) >= std::abs(ly);
  for (const float ox : {-1.5f, 1.5f}) {
    const int ex = static_cast<int>(std::floor(left + r + ox - 1)) + sx, ey = static_cast<int>(std::floor(top + r - 2)) + sy;
    for (int b = 0; b < 2; ++b) {
      for (int a = 0; a < 2; ++a) {
        const bool pupil = !hurt && (across ? a == (lx > 0) : b == (ly > 0));
        dot(t, ex + a, ey + b, pupil ? ink : white);
      }
    }
  }
}

}  // namespace ui
