#pragma once

#include <cstdint>

// Pixel art without M5 code, so that a host program can render it to a file.
namespace ui {

// One art pixel is kArt x kArt screen pixels. Art pixel (ax, ay) covers the screen pixels from (kArt ax, kArt ay).
constexpr int kArt = 2;

// A 16-bit sprite buffer of w x h pixels that shows the screen area from (x0, y0).
struct Target {
  uint16_t* buf;
  int w, h, x0, y0;
};

struct Rgb {
  uint8_t r, g, b;
};

// The color in the byte order of the M5GFX 16-bit sprites.
constexpr uint16_t raw(Rgb c) {
  const uint16_t v = static_cast<uint16_t>((c.r >> 3) << 11 | (c.g >> 2) << 5 | c.b >> 3);
  return static_cast<uint16_t>(v << 8 | v >> 8);
}

// The color a part of the way from a to b.
constexpr Rgb mix(Rgb a, Rgb b, float part) {
  return {static_cast<uint8_t>(a.r + (b.r - a.r) * part), static_cast<uint8_t>(a.g + (b.g - a.g) * part),
          static_cast<uint8_t>(a.b + (b.b - a.b) * part)};
}

// The raw color of c at screen pixel (x, y) with a 4 x 4 ordered dither. The average of each 4 x 4 block is c, so a
// slow gradient shows no bands.
inline uint16_t dither(Rgb c, int x, int y) {
  static constexpr uint8_t kBayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
  const int t = kBayer[(y & 3) * 4 + (x & 3)];
  auto level = [t](int v, int bits) {
    const int q = (v + t * (256 >> bits) / 16) >> (8 - bits), top = (1 << bits) - 1;
    return q < top ? q : top;
  };
  const int v = level(c.r, 5) << 11 | level(c.g, 6) << 5 | level(c.b, 5);
  return static_cast<uint16_t>((v << 8 | v >> 8) & 0xFFFF);
}

// Sets art pixel (ax, ay) to the raw color. The target clips it.
inline void dot(const Target& t, int ax, int ay, uint16_t color) {
  const int x = ax * kArt - t.x0, y = ay * kArt - t.y0;
  for (int j = y < 0 ? -y : 0; j < kArt && y + j < t.h; ++j) {
    for (int i = x < 0 ? -x : 0; i < kArt && x + i < t.w; ++i) t.buf[(y + j) * t.w + x + i] = color;
  }
}

// Calls paint(ax, ay) for each art pixel that touches the screen area (x, y, w, h) and the target.
template <typename Paint>
void eachArt(const Target& t, int x, int y, int w, int h, Paint paint) {
  const int left = x > t.x0 ? x : t.x0, top = y > t.y0 ? y : t.y0;
  const int right = x + w < t.x0 + t.w ? x + w : t.x0 + t.w, bottom = y + h < t.y0 + t.h ? y + h : t.y0 + t.h;
  if (left >= right || top >= bottom) return;
  for (int ay = top / kArt; ay * kArt < bottom; ++ay) {
    for (int ax = left / kArt; ax * kArt < right; ++ax) paint(ax, ay);
  }
}

// Draws a sprite of n rows with its top left art pixel at (ax, ay). '.' is clear. ink(c) gives the raw color of c.
template <typename Ink>
void stamp(const Target& t, int ax, int ay, const char* const* rows, int n, Ink ink) {
  for (int j = 0; j < n; ++j) {
    for (int i = 0; rows[j][i]; ++i) {
      if (rows[j][i] != '.') dot(t, ax + i, ay + j, ink(rows[j][i]));
    }
  }
}

// Darkens the art pixels of the screen area (x, y, w, h) to a quarter, so that text on it is easy to read.
// The corner art pixels stay, so that the area looks round.
inline void dim(const Target& t, int x, int y, int w, int h) {
  const int left = x / kArt, top = y / kArt, right = (x + w - 1) / kArt, bottom = (y + h - 1) / kArt;
  eachArt(t, x, y, w, h, [&](int ax, int ay) {
    if ((ax == left || ax == right) && (ay == top || ay == bottom)) return;
    // The first pixel of the art pixel in the target.
    const int sx = ax * kArt > t.x0 ? ax * kArt - t.x0 : 0, sy = ay * kArt > t.y0 ? ay * kArt - t.y0 : 0;
    uint16_t v = t.buf[sy * t.w + sx];
    v = static_cast<uint16_t>((v << 8 | v >> 8) >> 2 & 0x39E7);
    dot(t, ax, ay, static_cast<uint16_t>(v << 8 | v >> 8));
  });
}

// A hash of an art pixel for fixed random details, such as stars in the sky.
constexpr uint32_t hash(int ax, int ay) {
  return (static_cast<uint32_t>(ax) * 73856093u ^ static_cast<uint32_t>(ay) * 19349663u) * 2654435761u >> 16;
}

}  // namespace ui
