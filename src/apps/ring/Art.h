#pragma once

#include <Pixel.h>
#include <Ring.h>

// The pixel art of Ring run, without M5 code.
namespace ring::art {

// Paints the sky with stars on the screen area (x, y, w, h) of t.
void sky(const ui::Target& t, int x, int y, int w, int h);

// Paints the coins, the track of run and the black screen edge on the screen area (x, y, w, h) of t.
// It does not touch the sky inside the coins, where the HUD is. (cx, cy): the screen center.
void track(const ui::Target& t, const Run& run, int cx, int cy, int x, int y, int w, int h);

// Draws a coin with its top left art pixel at (ax, ay). A coin is 8 x 8 art pixels.
void coin(const ui::Target& t, int ax, int ay);

}  // namespace ring::art
