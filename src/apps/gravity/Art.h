#pragma once

#include <Gravity.h>
#include <Pixel.h>

// The pixel art of the Gravity maze, without M5 code.
namespace gravity::art {

// The colors of a level. Each level takes them from a scene of the Iznanka book.
struct Palette {
  ui::Rgb bg, wall, dark, edge;
  // Wood planks. Otherwise bricks.
  bool planks;
};

const Palette& palette(int level);

// Draws a block of kind BlockA or BlockB with its top left art pixel at (ax, ay).
void block(const ui::Target& t, int ax, int ay, Tile kind, bool solid);

// Paints tile (col, row) of level l in game g on t.
void paintTile(const ui::Target& t, const Game& g, const Level& l, int col, int row, const Palette& p);

}  // namespace gravity::art
