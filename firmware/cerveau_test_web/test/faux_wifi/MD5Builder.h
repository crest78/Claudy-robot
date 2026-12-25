#pragma once
#include "Arduino.h"
struct MD5Builder { void begin() {} void add(const String&) {} void calculate() {} String toString() { return ""; } };
