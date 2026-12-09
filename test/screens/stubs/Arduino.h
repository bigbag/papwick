#pragma once

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

uint32_t millis();
void delay(uint32_t ms);

struct HostSerial {
  void print(const char* s) { fputs(s, stderr); }
};
extern HostSerial Serial;

struct HostEsp {
  uint32_t getFreePsram() { return 8u << 20; }
  uint64_t getEfuseMac() { return 0x0000A1B2C3D4E5F6ull; }
  void restart() { exit(0); }
};
extern HostEsp ESP;

inline int esp_reset_reason() { return 1; }
