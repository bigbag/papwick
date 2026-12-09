#pragma once

#include <cstddef>
#include <cstdint>

struct IPAddress {
  explicit IPAddress(uint32_t ip = 0) : ip(ip) {}
  operator uint32_t() const { return ip; }
  uint32_t ip;
};

// Has no network: it sends nothing and receives nothing.
class WiFiUDP {
 public:
  bool begin(uint16_t) { return true; }
  void stop() {}
  int parsePacket() { return 0; }
  int read(uint8_t*, size_t) { return 0; }
  void clear() {}
  IPAddress remoteIP() { return IPAddress(); }
  int beginPacket(IPAddress, uint16_t) { return 1; }
  size_t write(const uint8_t*, size_t len) { return len; }
  int endPacket() { return 1; }
};
