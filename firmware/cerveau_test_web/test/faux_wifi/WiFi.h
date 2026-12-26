#pragma once
#include "Arduino.h"
struct IPAddress { uint8_t o[4]; IPAddress(uint8_t a = 0, uint8_t b = 0, uint8_t c = 0, uint8_t d = 0) : o{a, b, c, d} {} String toString() const { return "ip"; } };
#define INADDR_NONE_ IPAddress()
#undef INADDR_NONE
#define INADDR_NONE IPAddress()
struct Stream { virtual int available() = 0; virtual ~Stream() {} };
namespace fs { struct File : Stream { bool isDirectory() { return false; } size_t size() { return 0; } String name() { return ""; } int available() override { return 0; } operator bool() { return false; } void close() {} };
  struct FS { bool exists(const String&) { return false; } File open(const String&, const char* = "") { return File(); } }; }
using namespace fs;
// Même comportement que WiFiClient 2.0.17 : connected() reste vrai tant que l'autre côté n'a pas FERMÉ la connexion
struct WiFiClient {
  std::shared_ptr<int> f; uint32_t attente = 1000;
  WiFiClient() {} explicit WiFiClient(int s) : f(new int(s), [](int* p) { ::close(*p); delete p; }) {}
  explicit operator bool() { return f && connected(); }
  int fd() const { return f ? *f : -1; }
  uint8_t connected() { if (!f) return 0; char c; int r = recv(*f, &c, 1, MSG_PEEK | MSG_DONTWAIT); return r > 0 || (r < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)); }
  int available() { if (!f) return 0; char c[2048]; int r = recv(*f, c, sizeof c, MSG_PEEK | MSG_DONTWAIT); return r > 0 ? r : 0; }
  int read() { if (!f) return -1; uint8_t c; return recv(*f, &c, 1, MSG_DONTWAIT) == 1 ? c : -1; }
  int lire_() { uint32_t t = millis(); do { int c = read(); if (c >= 0) return c; delay(1); } while (millis() - t < attente); return -1; }
  String readStringUntil(char fin) { String r; for (int c = lire_(); c >= 0 && c != fin; c = lire_()) r.s += (char)c; return r; }
  size_t readBytes(char* b, size_t n) { size_t k = 0; for (int c; k < n && (c = lire_()) >= 0;) b[k++] = c; return k; }
  size_t readBytes(uint8_t* b, size_t n) { return readBytes((char*)b, n); }
  void setTimeout(uint32_t s) { attente = s * 1000; } void flush() {} void stop() { f.reset(); }
  size_t write(const char* b, size_t n) { return f ? ::send(*f, b, n, MSG_NOSIGNAL) : 0; } size_t write(const uint8_t* b, size_t n) { return write((const char*)b, n); }
  size_t write_P(const char* b, size_t n) { return write(b, n); } template <class T> size_t write(T&) { return 0; }
  IPAddress localIP() { return IPAddress(); } IPAddress remoteIP() { return IPAddress(); }
};
struct WiFiServer {
  int s = -1, port; WiFiServer(IPAddress, int p) : port(p) {} WiFiServer(int p) : port(p) {}
  void begin(uint16_t p = 0) { if (p) port = p; s = socket(AF_INET, SOCK_STREAM, 0); int un = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &un, sizeof un);
    sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(portEssai()); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); assert(!bind(s, (sockaddr*)&a, sizeof a)); listen(s, 4); fcntl(s, F_SETFL, O_NONBLOCK); }
  int pris = -1;                                                    // comme sur la carte : hasClient() accepte, available() rend
  bool hasClient() { if (pris < 0) pris = accept(s, nullptr, nullptr); return pris >= 0; }
  WiFiClient available() { int c = pris >= 0 ? pris : accept(s, nullptr, nullptr); pris = -1; return c < 0 ? WiFiClient() : WiFiClient(c); }
  void close() {} void setNoDelay(bool) {} static int &portEssai() { static int p = 18080; return p; }
};
#define WL_CONNECTED 3
#define WIFI_STA 1
enum WiFiEvent_t { ARDUINO_EVENT_WIFI_STA_DISCONNECTED = 0, ARDUINO_EVENT_WIFI_STA_GOT_IP = 1 };
struct WiFiEventInfo_t { struct { uint8_t reason; } wifi_sta_disconnected; };
struct { std::function<void(WiFiEvent_t, WiFiEventInfo_t)> quand[2]; void onEvent(std::function<void(WiFiEvent_t, WiFiEventInfo_t)> f, WiFiEvent_t e) { quand[e] = f; }
  void arrive(WiFiEvent_t e, uint8_t raison = 0) { WiFiEventInfo_t i; i.wifi_sta_disconnected.reason = raison; quand[e](e, i); } int RSSI() { return -61; }
  int status() { return WL_CONNECTED; } int channel() { return 6; } void disconnect(bool, bool) {} void mode(int) {} void setSleep(bool) {} void setHostname(const char*) {}
  template <class... A> void config(A...) {} template <class... A> void begin(A...) {} IPAddress localIP() { return IPAddress(); } } inline WiFi;
