#pragma once

#include "Pixel.h"

namespace ui {

// Draws the hero of the platform games on t: a pixel art ball with eyes, size art pixels wide.
// (x, y): the center of the ball in screen pixels. (upX, upY): the unit vector from the ground to the center.
// facing 1 looks 90 degrees clockwise from up, -1 looks the other way.
void hero(const Target& t, float x, float y, float upX, float upY, int facing, bool hurt, int size);

}  // namespace ui
