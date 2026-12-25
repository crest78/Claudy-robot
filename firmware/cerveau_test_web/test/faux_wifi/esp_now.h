#pragma once
#include <cstdint>
#define ESP_OK 0
extern int esp_now_send(const uint8_t*, const uint8_t* d, int n);      // le test écoute
