#pragma once
#include "Arduino.h"
#define UPDATE_SIZE_UNKNOWN 0xFFFFFFFF
struct { size_t ecrit = 0; bool fini = false, annule = false; bool begin(size_t) { ecrit = 0; fini = annule = false; return true; } size_t write(uint8_t*, size_t n) { ecrit += n; return n; }
  bool end(bool) { return fini = true; } void abort() { annule = true; } const char* errorString() { return ""; } } inline Update;
