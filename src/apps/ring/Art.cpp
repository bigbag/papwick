#include "Art.h"

#include <algorithm>
#include <cmath>

namespace ring::art {

namespace {

// The track changes its colors each kZoneCells cells. The colors come from the scenes of the Iznanka book.
constexpr int kZoneCells = 150;
struct Zone {
  ui::Rgb wall, dark, edge;
};
constexpr Zone kZones[] = {
    {{141, 60, 80}, {94, 37, 53}, {217, 98, 117}},   // coral cat room
    {{120, 82, 50}, {72, 50, 32}, {226, 156, 77}},   // paw observatory
    {{104, 72, 112}, {66, 45, 74}, {179, 159, 185}}, // jellyfish station
    {{31, 78, 121}, {20, 54, 86}, {120, 180, 225}},  // glass sea
    {{36, 108, 73}, {7, 51, 41}, {140, 192, 132}},   // listening forest
    {{71, 106, 140}, {52, 63, 87}, {221, 195, 161}}, // twin shadows airlock
};
constexpr int kZoneCount = sizeof(kZones) / sizeof(*kZones);
// The stars are dim and grey, so that the gold coins stand out.
constexpr ui::Rgb kSky = {21, 30, 34}, kStar = {48, 60, 66}, kPit = {6, 9, 11};
// A cell repaint covers the band from the coins to the screen edge. The edge line of the ground is kTop px wide.
constexpr float kEdgeR = 236, kTop = 3;

const char* const kCoin[] = {"..KKKK..", ".KYYYYK.", "KYYWYYyK", "KYWYYYyK", "KYYYYYyK", "KYYYYyyK", ".KyyyyK.", "..KKKK.."};
constexpr int kCoinArt = 8;

uint16_t skyAt(int ax, int ay) {
  return ui::raw(ui::hash(ax, ay) % 131 ? kSky : kStar);
}

uint16_t ink(char c) {
  return c == 'Y'   ? ui::raw({215, 171, 103})
         : c == 'y' ? ui::raw({158, 116, 56})
         : c == 'W' ? ui::raw({255, 255, 255})
                    : ui::raw({25, 35, 41});
}

// The top left art pixel of the coin of cell k.
void coinAt(int k, int cx, int cy, int& ax, int& ay) {
  const float a = angle(k + 0.5f), r = kGroundR - kCoinH;
  ax = static_cast<int>(std::floor((cx + r * std::cos(a)) / ui::kArt)) - kCoinArt / 2;
  ay = static_cast<int>(std::floor((cy + r * std::sin(a)) / ui::kArt)) - kCoinArt / 2;
}

}  // namespace

void coin(const ui::Target& t, int ax, int ay) { ui::stamp(t, ax, ay, kCoin, kCoinArt, ink); }

void sky(const ui::Target& t, int x, int y, int w, int h) {
  ui::eachArt(t, x, y, w, h, [&](int ax, int ay) { ui::dot(t, ax, ay, skyAt(ax, ay)); });
}

void track(const ui::Target& t, const Run& run, int cx, int cy, int x, int y, int w, int h) {
  // The slots hold the cells from oldest to kAhead cells ahead of the hero. A slot that changes gets a new cell.
  const float oldest = std::floor(run.pos()) + kAhead - kCells + 1;
  ui::eachArt(t, x, y, w, h, [&](int ax, int ay) {
    const float dx = ax * ui::kArt + 1 - cx, dy = ay * ui::kArt + 1 - cy, r = std::hypot(dx, dy);
    if (r >= kEdgeR) {
      ui::dot(t, ax, ay, 0);
      return;
    }
    if (r < kGroundR - kCoinH - kCoinArt * ui::kArt) return;
    uint16_t color = skyAt(ax, ay);
    // The track position of the pixel, in the cell range on the screen.
    float p = (kPi / 2 - std::atan2(dy, dx)) * kCells / (2 * kPi);
    p += kCells * std::ceil((oldest - p) / kCells);
    const int k = static_cast<int>(std::floor(p));
    auto cell = [&](int j) { return run.slot(slotOf(j)).cell; };
    if (r < kGroundR) {
      for (int j = k - 1; j <= k + 1; ++j) {
        if (!run.slot(slotOf(j)).coin) continue;
        int left, top;
        coinAt(j, cx, cy, left, top);
        if (ax < left || ay < top || ax >= left + kCoinArt || ay >= top + kCoinArt) continue;
        const char c = kCoin[ay - top][ax - left];
        if (c != '.') color = ink(c);
      }
      ui::dot(t, ax, ay, color);
      return;
    }
    const Zone& z = kZones[std::max(k, 0) / kZoneCells % kZoneCount];
    const float f = p - k;
    if (cell(k) == Cell::Gap) {
      color = ui::raw(kPit);
    } else if (r < kGroundR + kTop || (f < 0.1f && cell(k - 1) == Cell::Gap) || (f > 0.9f && cell(k + 1) == Cell::Gap)) {
      color = ui::raw(z.edge);
    } else {
      // Rows of bricks, two bricks in each cell, each second row moved by half a brick.
      const float depth = r - kGroundR - kTop;
      const int row = static_cast<int>(depth / 8);
      const float along = f * 2 + (row % 2) * 0.5f;
      const bool joint = std::fmod(depth, 8.0f) >= 6 || along - std::floor(along) < 0.18f;
      color = ui::raw(joint ? z.dark : std::fmod(depth, 8.0f) < 2 ? ui::mix(z.wall, z.edge, 0.25f) : z.wall);
    }
    ui::dot(t, ax, ay, color);
  });
}

}  // namespace ring::art
