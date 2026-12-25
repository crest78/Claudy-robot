// Une fausse carte ESP32 pour PC : juste ce qu'il faut au VRAI serveur web du cœur 2.0.17 et à claudy_maj.h (test_envoi_coupe.cpp)
#pragma once
#include <algorithm>
#include <atomic>
#include <cassert>
#include <cerrno>
#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <strings.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <poll.h>
#include <unistd.h>
#include <fcntl.h>
using std::min; using std::max;
typedef bool boolean; typedef uint8_t byte;
#define PROGMEM
#define PGM_P const char*
#define PGM_VOID_P const void*
#define PSTR(x) x
#define F(x) x
#define FPSTR(x) x
#define strlen_P strlen
#define memccpy_P memccpy
#define strcpy_P strcpy
#define pgm_read_byte(p) (*(const uint8_t*)(p))
#define log_v(...)
#define log_d(...)
#define log_i(...)
#define log_w(...)
#define log_e(...)
#define __unused_ __attribute__((unused))
struct __FlashStringHelper;
inline uint32_t millis() { static auto t0 = std::chrono::steady_clock::now(); return 1000 + std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count(); }
inline void delay(uint32_t ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
inline void yield() {}
inline uint32_t esp_random() { return rand(); }
#define RTC_NOINIT_ATTR
#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_8BIT 2
inline std::atomic<uint32_t> memoireLibre{150000};
inline uint32_t heap_caps_get_free_size(int) { return memoireLibre; }
inline uint32_t heap_caps_get_largest_free_block(int) { return memoireLibre / 2; }
struct String {
  std::string s;
  String() {} String(const char* c) : s(c ? c : "") {} String(const std::string& c) : s(c) {} String(char c) : s(1, c) {}
  template <class T, class = std::enable_if_t<std::is_integral<T>::value && !std::is_same<T, char>::value>> String(T v) : s(std::to_string(v)) {}
  String(unsigned v, int base) { char b[16]; snprintf(b, 16, base == 16 ? "%x" : "%u", v); s = b; }
  size_t length() const { return s.size(); } const char* c_str() const { return s.c_str(); } bool reserve(size_t) { return true; }
  int indexOf(char c, int d = 0) const { auto p = s.find(c, d); return p == s.npos ? -1 : (int)p; }
  int indexOf(const String& c, int d = 0) const { auto p = s.find(c.s, d); return p == s.npos ? -1 : (int)p; }
  String substring(int a) const { return a >= (int)s.size() ? "" : s.substr(a); }
  String substring(int a, int b) const { if (b < 0) b = s.size(); return a >= (int)s.size() || b <= a ? "" : s.substr(a, b - a); }
  bool equals(const String& o) const { return s == o.s; } bool equalsIgnoreCase(const String& o) const { return !strcasecmp(c_str(), o.c_str()); }
  bool startsWith(const String& o) const { return s.rfind(o.s, 0) == 0; }
  bool endsWith(const String& o) const { return s.size() >= o.s.size() && !s.compare(s.size() - o.s.size(), o.s.size(), o.s); }
  bool equalsConstantTime(const String& o) const { return s == o.s; }
  int toInt() const { return atoi(c_str()); }
  void trim() { while (s.size() && isspace(s.back())) s.pop_back(); while (s.size() && isspace(s[0])) s.erase(0, 1); }
  void replace(const String& a, const String& b) { for (size_t p = 0; (p = s.find(a.s, p)) != s.npos; p += b.s.size()) s.replace(p, a.s.size(), b.s); }
  char operator[](int i) const { return i < (int)s.size() ? s[i] : 0; } char charAt(int i) const { return (*this)[i]; }
  String& operator+=(const String& o) { s += o.s; return *this; }
  bool operator==(const String& o) const { return s == o.s; } bool operator!=(const String& o) const { return s != o.s; }
  explicit operator bool() const { return true; }
};
inline String& operator+(const String& a, const String& b) { return *new String(a.s + b.s); }   // lvalue, comme sur la carte (fuite sans importance ici)
struct { template <class... A> void printf(const char* f, A... a) { ::printf("      "); if constexpr (sizeof...(a) == 0) fputs(f, stdout); else ::printf(f, a...); fflush(stdout); }
  void println(const char* t) { ::printf("      %s\n", t); fflush(stdout); } } inline Serial;
extern void redemarrer();                      // le test décide
struct { void restart() { redemarrer(); } } inline ESP;
inline void esp_restart() { redemarrer(); }
#define pdPASS 1
#define pdMS_TO_TICKS(x) (x)
inline void vTaskDelay(uint32_t t) { delay(t); }
inline int xTaskCreate(void (*f)(void*), const char*, int, void* a, int, void*) { std::thread(f, a).detach(); return pdPASS; }
#define CONFIG_IDF_FIRMWARE_CHIP_ID 9
