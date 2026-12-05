#include "Power.h"

#include <Logging.h>
#include <M5Unified.h>

#include <algorithm>
#include <cmath>

namespace board {

namespace {

constexpr const char* TAG = "POWER";
constexpr uint8_t kDimBrightness = 20;
constexpr int kUsbPresentMv = 4000;
constexpr uint32_t kLedCheckMs = 2000;
// 80 MHz is the lowest clock that keeps the PLL, so USB, Wi-Fi and I2S continue to work.
constexpr uint32_t kIdleMhz = 80, kActiveMhz = 240;
constexpr uint8_t kImuAddr = 0x68, kImuPwrConf = 0x7C, kImuPwrCtrl = 0x7D;
constexpr uint32_t kI2cHz = 400000;

Light current = Light::On;
uint8_t brightness = 160;
uint32_t lastInputMs = 0;
// The last input or wake(). Unlike lastInputMs, a kept screen does not change it.
uint32_t lastUserMs = 0;

void applyBrightness() {
  if (current != Light::Off) {
    M5.Display.setBrightness(current == Light::Dim ? std::min(brightness, kDimBrightness) : brightness);
  }
}

}  // namespace

void setBrightness(uint8_t level) {
  brightness = level;
  applyBrightness();
}

void setLight(Light next) {
  if (next == current) return;
  if (next == Light::Off) {
    M5.Display.sleep();
    setCpuFrequencyMhz(kIdleMhz);
  } else if (current == Light::Off) {
    setCpuFrequencyMhz(kActiveMhz);
    M5.Display.wakeup();
  }
  current = next;
  applyBrightness();
  LOG_INF(TAG, "Screen %s", next == Light::On ? "on" : (next == Light::Dim ? "dim" : "off"));
}

Light light() { return current; }

void wake() {
  lastInputMs = lastUserMs = millis();
  setLight(Light::On);
}

bool updateLight(const Input& in, uint32_t offMs) {
  const uint32_t now = millis();
  if (in.any()) {
    lastInputMs = lastUserMs = now;
    const bool wasOff = current == Light::Off;
    setLight(Light::On);
    return wasOff;
  }
  // Without input the light only goes down, so a screen that the user turned off stays off.
  if (offMs == 0) {
    lastInputMs = now;
  } else if (now - lastInputMs >= offMs) {
    setLight(Light::Off);
  } else if (now - lastInputMs >= offMs / 2 && current == Light::On) {
    setLight(Light::Dim);
  }
  return false;
}

uint32_t idleMs() { return millis() - lastUserMs; }

bool onUsb() { return M5.Power.getVBUSVoltage() > kUsbPresentMv; }

int batteryLevel() { return M5.Power.getBatteryLevel(); }

void updateChargeLed() {
  static uint32_t lastCheck = 0;
  static int ledOn = -1;
  const uint32_t ms = millis();
  if (lastCheck && ms - lastCheck < kLedCheckMs) return;
  lastCheck = ms;
  const bool charging = onUsb() && batteryLevel() < 100;
  if (ledOn == static_cast<int>(charging)) return;
  if (!M5.Power.M5pm1.setLedEnLevel(charging)) {
    LOG_WRN(TAG, "Charge LED write failed");
    return;
  }
  ledOn = charging;
  LOG_INF(TAG, "Charge LED %s", charging ? "on" : "off");
}

void powerOff() {
  LOG_INF(TAG, "Power off");
  M5.Power.powerOff();
  delay(1000);
  LOG_WRN(TAG, "Power off failed, restart");
  ESP.restart();
}

void imuOff() {
  // PWR_CTRL 0 stops all sensors. PWR_CONF 0x03 is the reset value with the advanced power save.
  if (!M5.In_I2C.writeRegister8(kImuAddr, kImuPwrCtrl, 0x00, kI2cHz) ||
      !M5.In_I2C.writeRegister8(kImuAddr, kImuPwrConf, 0x03, kI2cHz)) {
    LOG_ERR(TAG, "IMU suspend failed");
  }
}

bool imuOn() {
  // The BMI270 accepts writes 450 us after it leaves the advanced power save. PWR_CTRL 0x04 starts the accelerometer.
  const bool ok = M5.In_I2C.writeRegister8(kImuAddr, kImuPwrConf, 0x00, kI2cHz);
  delayMicroseconds(500);
  if (ok && M5.In_I2C.writeRegister8(kImuAddr, kImuPwrCtrl, 0x04, kI2cHz)) return true;
  LOG_ERR(TAG, "IMU start failed");
  // The caller keeps the IMU as off, so put back the power save now.
  imuOff();
  return false;
}

bool tilt(float& x, float& y) {
  float ax, ay, az;
  if (!M5.Imu.getAccel(&ax, &ay, &az)) return false;
  // The sensor x axis points to the bottom of the screen and its y axis points to the right.
  // The sensor measures the reaction to gravity. An axis that points to the low side reads negative.
  x = -ay;
  y = -ax;
  return true;
}

bool accel(float& g) {
  float ax, ay, az;
  if (!M5.Imu.getAccel(&ax, &ay, &az)) return false;
  g = sqrtf(ax * ax + ay * ay + az * az);
  return true;
}

}  // namespace board
