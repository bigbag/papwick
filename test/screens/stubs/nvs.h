#pragma once

#include <cstddef>
#include <cstdint>

typedef int esp_err_t;
typedef uint32_t nvs_handle_t;
#define ESP_OK 0
enum nvs_open_mode_t { NVS_READONLY, NVS_READWRITE };

inline esp_err_t nvs_open(const char*, nvs_open_mode_t, nvs_handle_t* h) {
  *h = 0;
  return ESP_OK;
}
inline esp_err_t nvs_get_used_entry_count(nvs_handle_t, size_t* n) {
  *n = 0;
  return ESP_OK;
}
inline void nvs_close(nvs_handle_t) {}
