#include "Art.h"

namespace gravity::art {

namespace {

constexpr ui::Rgb kInk = {25, 35, 41}, kWhite = {255, 255, 255};
constexpr ui::Rgb kBlockA = {225, 150, 70}, kBlockB = {231, 147, 188};
constexpr int kSide = kTile / ui::kArt;

// The levels take these palettes in turn.
constexpr Palette kPalettes[] = {
    {{21, 30, 34}, {141, 60, 80}, {94, 37, 53}, {217, 98, 117}, false},     // coral cat room
    {{16, 26, 29}, {120, 82, 50}, {72, 50, 32}, {226, 156, 77}, true},      // paw observatory
    {{244, 226, 173}, {62, 93, 68}, {42, 64, 47}, {120, 168, 92}, false},   // crescent garden
    {{14, 23, 28}, {78, 54, 84}, {46, 33, 54}, {154, 110, 157}, false},     // jellyfish station
    {{7, 26, 44}, {9, 50, 107}, {4, 37, 79}, {120, 180, 225}, false},       // glass sea
    {{30, 24, 24}, {122, 68, 38}, {72, 40, 28}, {212, 147, 57}, true},      // echo archive
    {{13, 22, 25}, {6, 75, 54}, {7, 51, 41}, {85, 151, 104}, false},        // listening forest
    {{241, 235, 213}, {25, 68, 91}, {14, 44, 60}, {46, 182, 199}, false},   // tide room
    {{13, 19, 22}, {91, 37, 41}, {47, 26, 33}, {204, 67, 67}, false},       // heart of the purr
    {{247, 227, 208}, {72, 45, 74}, {46, 28, 48}, {207, 166, 187}, true},   // jellyfish market
    {{13, 25, 38}, {52, 63, 87}, {31, 39, 56}, {221, 195, 161}, true},      // twin shadows airlock
    {{174, 138, 176}, {73, 48, 65}, {46, 30, 41}, {239, 168, 155}, false},  // upside-down gravity dock
};
constexpr int kPaletteCount = sizeof(kPalettes) / sizeof(*kPalettes);

const char* const kStar[] = {
    "......K......", ".....KYK.....", ".....KYK.....", "....KYYYK....", "KKKKKYWYKKKKK",
    ".KYYYYYYYYYK.", "..KYYYYYYYK..", "...KYYYYYK...", "...KYYyYYK...", "..KYYKKKYYK..",
    "..KYK...KYK..", ".KYK.....KYK.", ".KK.......KK.",
};
const char* const kSpike[] = {
    "......K......", "..K..KSK..K..", "..KK.KSK.KK..", "...KKSSSKK...", "....KSSSK....",
    ".KKKSSsSSKKK.", "KSSSSsssSSSSK", ".KKKSSsSSKKK.", "....KSSSK....", "...KKSSSKK...",
    "..KK.KSK.KK..", "..K..KSK..K..", "......K......",
};
const char* const kExit[] = {
    "....KKKKK....", "..KKMMMMMKK..", ".KMMmmmmmMMK.", ".KMmKKKKKmMK.", "KMmK.....KmMK",
    "KMmK..W..KmMK", "KMmK.WMW.KmMK", "KMmK..W..KmMK", "KMmK.....KmMK", ".KMmKKKKKmMK.",
    ".KMMmmmmmMMK.", "..KKMMMMMKK..", "....KKKKK....",
};

uint16_t ink(char c) {
  switch (c) {
    case 'Y':
      return ui::raw({215, 171, 103});
    case 'y':
      return ui::raw({158, 116, 56});
    case 'S':
      return ui::raw({243, 230, 204});
    case 's':
      return ui::raw({185, 162, 126});
    case 'M':
      return ui::raw({130, 210, 174});
    case 'm':
      return ui::raw({63, 142, 114});
    case 'W':
      return ui::raw(kWhite);
    default:
      return ui::raw(kInk);
  }
}

// The wall at art pixel (u, v): rows of 3 art pixels and a joint, cut into bricks or planks.
ui::Rgb wall(int u, int v, const Palette& p) {
  const int row = v / 4;
  if (v % 4 == 3) return p.dark;
  const bool joint = p.planks ? (u + row * 5) % 13 == 0 : (u + row % 2 * 3) % 6 == 5;
  if (joint) return p.dark;
  return v % 4 == 0 ? ui::mix(p.wall, p.edge, 0.25f) : p.wall;
}

}  // namespace

// A solid block has a light top left and a dark bottom right. An open block shows only a dotted outline.
void block(const ui::Target& t, int ax, int ay, Tile kind, bool solid) {
  const ui::Rgb color = kind == Tile::BlockA ? kBlockA : kBlockB;
  const uint16_t main = ui::raw(color), light = ui::raw(ui::mix(color, kWhite, 0.45f));
  const uint16_t dark = ui::raw(ui::mix(color, kInk, 0.4f)), line = ui::raw(kInk);
  for (int j = 0; j < kSide; ++j) {
    for (int i = 0; i < kSide; ++i) {
      const bool edge = i == 0 || j == 0 || i == kSide - 1 || j == kSide - 1;
      if (!solid) {
        // The ink dots show on light backgrounds, the color dots on dark ones.
        if (edge && (i + j) % 2 == 0) ui::dot(t, ax + i, ay + j, (i + j) % 4 ? line : main);
        continue;
      }
      const bool center = i >= 5 && i <= 7 && j >= 5 && j <= 7;
      ui::dot(t, ax + i, ay + j,
              edge                                         ? line
              : i == 1 || j == 1                           ? light
              : i == kSide - 2 || j == kSide - 2 || center ? dark
                                                           : main);
    }
  }
}

const Palette& palette(int level) { return kPalettes[level % kPaletteCount]; }

void paintTile(const ui::Target& t, const Game& g, const Level& l, int col, int row, const Palette& p) {
  const int ax = col * kSide, ay = row * kSide;
  const Tile here = tile(l, col, row);
  if (here == Tile::Wall) {
    auto open = [&](int c, int r) { return tile(l, c, r) != Tile::Wall; };
    const bool left = open(col - 1, row), right = open(col + 1, row), up = open(col, row - 1),
               down = open(col, row + 1);
    const uint16_t edge = ui::raw(p.edge);
    for (int j = 0; j < kSide; ++j) {
      for (int i = 0; i < kSide; ++i) {
        const bool lit = (i == 0 && left) || (i == kSide - 1 && right) || (j == 0 && up) || (j == kSide - 1 && down);
        ui::dot(t, ax + i, ay + j, lit ? edge : ui::raw(wall(ax + i, ay + j, p)));
      }
    }
    return;
  }
  // The background has a few dust pixels.
  const uint16_t bg = ui::raw(p.bg), dust = ui::raw(ui::mix(p.bg, p.edge, 0.2f));
  for (int j = 0; j < kSide; ++j) {
    for (int i = 0; i < kSide; ++i) ui::dot(t, ax + i, ay + j, ui::hash(ax + i, ay + j) % 29 ? bg : dust);
  }
  switch (here) {
    case Tile::Spike:
      ui::stamp(t, ax, ay, kSpike, kSide, ink);
      break;
    case Tile::Star:
      if (g.starLeft(col, row)) ui::stamp(t, ax, ay, kStar, kSide, ink);
      break;
    case Tile::Exit:
      ui::stamp(t, ax, ay, kExit, kSide, ink);
      break;
    case Tile::BlockA:
    case Tile::BlockB:
      block(t, ax, ay, here, g.solid(col, row));
      break;
    default:
      break;
  }
}

}  // namespace gravity::art
