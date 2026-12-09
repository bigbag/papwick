#pragma once

#include <cstddef>
#include <string>

// Keeps the NVS data in RAM.
class Preferences {
 public:
  bool begin(const char* name, bool readOnly = false, const char* partition = nullptr);
  void end() {}
  bool clear();
  bool remove(const char* key);
  bool isKey(const char* key);
  size_t putBytes(const char* key, const void* value, size_t len);
  size_t getBytes(const char* key, void* buf, size_t maxLen);
  size_t putString(const char* key, const char* value);
  size_t getString(const char* key, char* value, size_t maxLen);

 private:
  std::string ns_;
};
