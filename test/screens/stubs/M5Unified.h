#pragma once

#include <Arduino.h>
#include <M5GFX.h>

// The display of the TriviaPOD as a sprite. M5GFX reports 468 x 468 on the device.
struct HostDisplay : M5Canvas {
  void setAutoDisplay(bool) {}
  void display(int, int, int, int) {}
};

struct HostM5 {
  HostDisplay Display;
  void update() {}
  int getBoard() const { return 30; }
};
extern HostM5 M5;
