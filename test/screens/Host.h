#pragma once

#include <Input.h>

#include <cstdint>
#include <ctime>

namespace host {

// 2026-12-09 10:08 UTC.
constexpr time_t kEpoch = 1796810880;
// The device time in ms. delay() moves it.
extern uint32_t ms;
// The input that the next board::poll() returns.
extern board::Input next;

}  // namespace host
