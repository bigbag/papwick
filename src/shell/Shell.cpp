#include "Shell.h"

#include <BoardSupport.h>
#include <I18n.h>
#include <Logging.h>
#include <Preferences.h>

#include <cstring>
#include <utility>

#include "Net.h"

namespace {

constexpr const char* TAG = "SHELL";
constexpr uint32_t kIdleMs = 10;
constexpr int kSyncMinBattery = 20;
// onUsb() is an I2C read, so the auto power off checks its blocks once per second.
constexpr uint32_t kAutoOffCheckMs = 1000;
constexpr int kMaxApps = 16;
// NVS limits a namespace, and thus an app id, to 15 characters.
constexpr size_t kOrderSize = kMaxApps * 16;

Preferences prefs;
sys::Device dev;
// The settings that NVS holds. A failed write returns dev to them.
sys::Device savedDev;
// The apps of src/main.cpp, and the same apps in the order of the user.
App* const* builtIn = nullptr;
App* appList[kMaxApps] = {};
int appCount = 0;
App* current = nullptr;
// The power question has its own redraw flag, so a background app cannot redraw it in each loop.
bool powerMenu = false, menuDirty = false, menuUsb = false;
uint32_t lastDrawMs = 0;
// The last check, and the last time that a block stopped the auto power off.
uint32_t autoOffCheckMs = 0, blockedAtMs = 0;

const char* resetReason() {
  static const char* const names[] = {
      "unknown",       "power-on", "external",     "software",  "panic", "interrupt watchdog",
      "task watchdog", "watchdog", "deep sleep",   "brownout",  "SDIO",  "USB",
      "JTAG",          "eFuse",    "power glitch", "CPU lockup"};
  const unsigned r = esp_reset_reason();
  return r < sizeof(names) / sizeof(*names) ? names[r] : "unknown";
}

const char* powerQuestion() { return menuUsb ? tr(SCREEN_OFF_Q) : tr(POWER_OFF_Q); }

void powerOff() {
  powerMenu = false;
  board::stopAudio();
  // With USB, the M5PM1 cuts only the display and the ESP32 continues to run. The app stays open.
  if (board::onUsb()) {
    current->dirty = true;
    board::setLight(board::Light::Off);
    return;
  }
  current->stop();
  if (board::light() != board::Light::Off) {
    ui::clear();
    ui::text(tr(POWER_OFF), ui::cx(), ui::cy(), &fonts::DejaVu24, ui::kGrey);
    ui::push();
    delay(500);
  }
  board::powerOff();
}

// On USB a power off cuts only the display, so USB blocks the auto power off.
bool autoPowerOffDue() {
  const uint32_t now = millis();
  if (now - autoOffCheckMs < kAutoOffCheckMs) return false;
  autoOffCheckMs = now;
  bool blocked = current->keepAwake() || net::busy() || board::onUsb();
  for (int i = 0; i < appCount && !blocked; ++i) blocked = appList[i]->busy();
  return sys::autoOffDue(now, board::idleMs(), blocked, sys::kPowerOffMin[dev.powerOff] * 60000u, blockedAtMs);
}

// The RTC has no battery, so a power off stops its time. Thus each start syncs the time.
void autoSync() {
  // Wi-Fi current peaks on a low battery can reset the device.
  const bool power = board::onUsb() || board::batteryLevel() >= kSyncMinBattery;
  if (power && net::networks().count > 0) net::startSync();
}

}  // namespace

void App::clearData() {
  Preferences p;
  if (!p.begin(info().id, false) || !p.clear()) LOG_ERR(TAG, "Clear '%s' failed", info().id);
  p.end();
}

namespace shell {

void begin(App* const* apps, int count) {
  builtIn = apps;
  appCount = count < kMaxApps ? count : kMaxApps;
  board::begin();
  board::imuOff();
  // On battery no serial host can connect, so the wait only delays the first frame.
  if (board::onUsb()) board::waitForSerial(1500);
  LOG_INF(TAG, "Papwick %s, built %s, reset: %s", PAPWICK_VERSION, __DATE__, resetReason());
  LOG_INF(TAG, "Board %d, display %dx%d, PSRAM free %u", static_cast<int>(M5.getBoard()), M5.Display.width(),
          M5.Display.height(), ESP.getFreePsram());
  if (!ui::begin()) {
    M5.Display.drawString(tr(OUT_OF_MEMORY), 160, 230);
    while (true) delay(1000);
  }
  if (!prefs.begin("sys", false)) LOG_ERR(TAG, "NVS open failed");
  sys::Device tmp;
  if (shell::load(prefs, "device", tmp) && sys::isValid(tmp)) {
    dev = tmp;
  } else {
    LOG_INF(TAG, "No valid device settings in NVS");
  }
  savedDev = dev;
  if (count > kMaxApps) LOG_ERR(TAG, "Only %d of %d apps fit", kMaxApps, count);
  loadAppOrder();
  net::begin();
  for (int i = 0; i < appCount; ++i) appList[i]->boot();
  LOG_INF(TAG, "Device: sleep %u, power off %u, units %u, volume %u, vibration %u, brightness %u, zone %d min",
          dev.sleep, dev.powerOff, dev.units, dev.volume, dev.vibration, dev.brightness, sys::kZones[dev.zone]);
  applyDevice();
  board::syncClock();
  LOG_INF(TAG, "Battery %d%%, USB %d", board::batteryLevel(), board::onUsb());
  autoSync();
  open(launcherApp());
}

void loop() {
  M5.update();
  const ui::Input in = board::poll();
  const uint32_t offMs = current->keepAwake() || net::busy() ? 0 : sys::kSleepSec[dev.sleep] * 1000u;
  const bool wakeOnly = board::updateLight(in, offMs);
  if (autoPowerOffDue()) {
    LOG_INF(TAG, "Auto power off after %u min", sys::kPowerOffMin[dev.powerOff]);
    powerOff();
  }
  if (wakeOnly) current->dirty = menuDirty = true;
  if (!wakeOnly) {
    if (in.redDouble) {
      powerMenu = menuDirty = true;
      menuUsb = board::onUsb();
    } else if (powerMenu) {
      if (in.green && board::onUsb() != menuUsb) {
        // The power source changed, so the question changes and needs a new answer.
        menuUsb = !menuUsb;
        menuDirty = true;
      } else if (in.green) {
        powerOff();
      } else if (in.blue || in.red) {
        powerMenu = false;
        current->dirty = true;
      }
    } else if (in.red) {
      if (current == &launcherApp()) {
        board::setLight(board::Light::Off);
      } else {
        home();
      }
    } else {
      current->update(in);
    }
  }
  for (int i = 0; i < appCount; ++i) appList[i]->background();
  board::updateAudio();
  board::updateChargeLed();
  net::updateSync();

  const uint32_t ms = millis();
  if (board::light() == board::Light::Off) {
    delay(20);
  } else if (powerMenu ? menuDirty : current->dirty) {
    lastDrawMs = ms;
    if (powerMenu) {
      menuDirty = false;
      ui::confirmDraw(powerQuestion(), tr(YES));
    } else {
      current->dirty = false;
      current->draw();
    }
    ui::push();
  } else if (ms - lastDrawMs >= current->frameMs()) {
    lastDrawMs = ms;
    if (!powerMenu) current->animate();
  } else {
    // The idle task halts the CPU until the next interrupt. A busy loop keeps the CPU at full power.
    delay(kIdleMs);
  }
}

void open(App& app) {
  if (current) current->stop();
  LOG_INF(TAG, "Open %s", app.info().name);
  current = &app;
  app.start();
  app.dirty = true;
}

void home() { open(launcherApp()); }

App* const* apps(int& count) {
  count = appCount;
  return appList;
}

void swapApps(int a, int b) {
  if (a < 0 || b < 0 || a >= appCount || b >= appCount) return;
  std::swap(appList[a], appList[b]);
}

bool saveAppOrder() {
  char text[kOrderSize] = "";
  for (int i = 0; i < appCount; ++i) {
    if (i) strlcat(text, ",", sizeof(text));
    strlcat(text, appList[i]->info().id, sizeof(text));
  }
  if (prefs.putString("order", text)) return true;
  LOG_ERR(TAG, "Save app order failed");
  return false;
}

void loadAppOrder() {
  char saved[kOrderSize] = "";
  if (prefs.isKey("order")) prefs.getString("order", saved, sizeof(saved));
  const char* ids[kMaxApps];
  int order[kMaxApps];
  for (int i = 0; i < appCount; ++i) ids[i] = builtIn[i]->info().id;
  sys::appOrder(saved, ids, appCount, order);
  for (int i = 0; i < appCount; ++i) appList[i] = builtIn[order[i]];
}

sys::Device& device() { return dev; }

const char* deviceName() { return dev.name[0] ? dev.name : board::wifi::deviceName(); }

bool saveDevice() {
  if (prefs.putBytes("device", &dev, sizeof(dev)) == sizeof(dev)) {
    savedDev = dev;
    return true;
  }
  LOG_ERR(TAG, "Save device settings failed");
  // The screen then shows the settings that the device keeps after a restart, and a retry writes again.
  dev = savedDev;
  return false;
}

void applyDevice() {
  board::setBrightness(sys::kBrightness[dev.brightness]);
  board::setVolume(sys::kVolumes[dev.volume]);
  board::setVibration(dev.vibration);
  char tz[16];
  sys::posixTz(sys::kZones[dev.zone], tz, sizeof(tz));
  board::setTimeZone(tz);
}

void resetAll() {
  LOG_WRN(TAG, "Reset all data");
  for (int i = 0; i < appCount; ++i) appList[i]->clearData();
  net::clear();
  if (!prefs.clear()) LOG_ERR(TAG, "NVS clear failed");
  ESP.restart();
}

}  // namespace shell
