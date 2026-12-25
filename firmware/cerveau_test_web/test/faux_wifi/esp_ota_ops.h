#pragma once
#include <cstdint>
struct esp_partition_t { const char* label; uint32_t size; };
inline const esp_partition_t* esp_ota_get_running_partition() { static esp_partition_t p = {"app0", 1310720}; return &p; }
inline const esp_partition_t* esp_ota_get_next_update_partition(void*) { return esp_ota_get_running_partition(); }
