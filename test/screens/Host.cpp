// The host side of the hardware: a fixed clock, a battery at 80 %, no radio and NVS in RAM.
#include "Host.h"

#include <BoardSupport.h>
#include <M5Unified.h>
#include <Preferences.h>
#include <esp_random.h>

#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <vector>

#include "shell/WifiSetup.h"

HostSerial Serial;
HostEsp ESP;
HostM5 M5;

namespace host {

uint32_t ms = 0;
board::Input next;

}  // namespace host

uint32_t millis() { return host::ms; }
void delay(uint32_t ms) { host::ms += ms; }

uint32_t esp_random() {
  static uint32_t state = 12345;
  state = state * 1664525u + 1013904223u;
  return state;
}

// The linker sends all calls of time() here (-Wl,--wrap=time).
extern "C" time_t __wrap_time(time_t* out) {
  const time_t t = host::kEpoch + host::ms / 1000;
  if (out) *out = t;
  return t;
}

namespace {

std::map<std::string, std::map<std::string, std::vector<uint8_t>>> nvs;

}  // namespace

bool Preferences::begin(const char* name, bool, const char*) {
  ns_ = name;
  return true;
}
bool Preferences::clear() {
  nvs[ns_].clear();
  return true;
}
bool Preferences::remove(const char* key) { return nvs[ns_].erase(key) > 0; }
bool Preferences::isKey(const char* key) { return nvs[ns_].count(key) > 0; }
size_t Preferences::putBytes(const char* key, const void* value, size_t len) {
  auto* p = static_cast<const uint8_t*>(value);
  nvs[ns_][key].assign(p, p + len);
  return len;
}
size_t Preferences::getBytes(const char* key, void* buf, size_t maxLen) {
  auto it = nvs[ns_].find(key);
  if (it == nvs[ns_].end() || it->second.size() > maxLen) return 0;
  memcpy(buf, it->second.data(), it->second.size());
  return it->second.size();
}
size_t Preferences::putString(const char* key, const char* value) { return putBytes(key, value, strlen(value) + 1); }
size_t Preferences::getString(const char* key, char* value, size_t maxLen) { return getBytes(key, value, maxLen); }

namespace board {

bool Input::any() const {
  return tap || hold || repeat || swipeLeft || swipeRight || swipeUp || swipeDown || blue || green || red || redDouble;
}

Input poll() {
  const Input in = host::next;
  host::next = {};
  return in;
}

void beginInput() {}
void begin() {}
void waitForSerial(unsigned long) {}
void setTimeZone(const char* tz) {
  setenv("TZ", tz, 1);
  tzset();
}
time_t syncClock() { return time(nullptr); }
void setClock(time_t) {}
bool clockValid() { return true; }
void startNtp() {}
bool ntpDone() { return true; }
void stopNtp() {}

void setBrightness(uint8_t) {}
void setLight(Light) {}
Light light() { return Light::On; }
void wake() {}
bool updateLight(const Input&, uint32_t) { return false; }
uint32_t idleMs() { return 0; }
bool onUsb() { return false; }
int batteryLevel() { return 80; }
void updateChargeLed() {}
void powerOff() {}
void imuOff() {}
bool imuOn() { return true; }
bool tilt(float& x, float& y) {
  x = y = 0;
  return true;
}
bool accel(float& g) {
  g = 1;
  return true;
}

void setVolume(uint8_t) {}
void setVibration(bool) {}
void beep(uint16_t, uint16_t, uint16_t) {}
void vibrate(uint16_t, uint16_t, uint8_t) {}
void updateAudio() {}
void stopAudio() {}
bool micBegin() { return true; }
int micLevel() { return 0; }
void micEnd() {}
bool voiceCaptureBegin(uint8_t) { return true; }
// Gives a steady noise, one frame for each 20 ms of device time.
bool voiceRead(int16_t* frame) {
  static uint32_t readMs = 0, noise = 1;
  if (host::ms - readMs < 20) return false;
  readMs = host::ms;
  for (int i = 0; i < kVoiceFrame; ++i) {
    noise = noise * 1664525u + 1013904223u;
    frame[i] = static_cast<int16_t>((noise >> 16) % 1201) - 600;
  }
  return true;
}
void voiceCaptureEnd() {}
bool voiceCanPlay() { return true; }
bool voicePlay(const int16_t*) { return true; }
bool voiceIdle() { return true; }
void voiceTone(uint16_t, uint16_t, uint16_t) {}
void voiceStop() {}

namespace wifi {

bool startScan() { return false; }
int scanResults(Network*, int) { return 0; }
bool startConnect(const char*, const char*) { return false; }
bool connected() { return false; }
bool startAp(const char*, const char*) { return false; }
void shutdown() {}
const char* deviceName() { return "Papwick-E5F6"; }
void setPowerSave(bool) {}

}  // namespace wifi
}  // namespace board

// The Wi-Fi setup needs a web server. The pictures do not show it, so it ends at once.
namespace wifisetup {

void begin() {}
bool update(const ui::Input&, bool&) { return false; }
void draw() {}
void end() {}

}  // namespace wifisetup
