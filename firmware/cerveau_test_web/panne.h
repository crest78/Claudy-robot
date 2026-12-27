// =====================================================================
//  panne.h — pourquoi le cerveau a-t-il redémarré ? (27 déc. 2026, plantage en 5G)
//
//  GET /panne -> temps de marche, cause du dernier démarrage, mémoire, et le résumé du dernier plantage gardé dans la
//  flash (partition coredump : il survit à une coupure de courant et à une mise à jour par Wi-Fi). Les adresses
//  « pile » se lisent avec xtensa-esp32s3-elf-addr2line et l'ELF du programme qui a planté (« elf » = son SHA256).
//  Copie allégée de base_roulante/src/panne.h (robot-claudy-deplacement).
// =====================================================================
#pragma once
#include <esp_core_dump.h>
#include <esp_flash.h>
#include <esp_system.h>

namespace panne {
RTC_NOINIT_ATTR uint32_t magie, demarrages, plantages;      // depuis la dernière coupure de courant
void demarrer() {                         // tout au début de setup()
  if (magie != 0xC1A0DEAD) { magie = 0xC1A0DEAD; demarrages = plantages = 0; }
  demarrages++;
  esp_reset_reason_t r = esp_reset_reason();
  if (r != ESP_RST_POWERON && r != ESP_RST_SW) plantages++;
}
const char* cause() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:   return "mise sous tension";
    case ESP_RST_SW:        return "redémarrage demandé";
    case ESP_RST_PANIC:     return "plantage";
    case ESP_RST_INT_WDT:   return "bloqué (interruptions)";
    case ESP_RST_TASK_WDT:  return "bloqué (tâche)";
    case ESP_RST_WDT:       return "bloqué (autre chien de garde)";
    case ESP_RST_BROWNOUT:  return "tension trop basse";
    case ESP_RST_EXT:       return "bouton reset";
    default:                return "inconnue";
  }
}
String json() {
  char j[300];
  snprintf(j, sizeof j, "{\"depuis_s\":%u,\"cause\":\"%s\",\"code\":%d,\"demarrages\":%u,\"plantages\":%u,"
    "\"memoire\":%u,\"memoire_min\":%u,\"bloc\":%u,\"pile_libre\":%u,\"plantage\":",
    (unsigned)(millis() / 1000), cause(), (int)esp_reset_reason(), (unsigned)demarrages, (unsigned)plantages, (unsigned)ESP.getFreeHeap(),
    (unsigned)ESP.getMinFreeHeap(), (unsigned)ESP.getMaxAllocHeap(), (unsigned)uxTaskGetStackHighWaterMark(nullptr));
  String s = j;
  esp_core_dump_summary_t* r = (esp_core_dump_summary_t*)malloc(sizeof(esp_core_dump_summary_t));
  if (r && esp_core_dump_image_check() == ESP_OK && esp_core_dump_get_summary(r) == ESP_OK) {
    snprintf(j, sizeof j, "{\"tache\":\"%.15s\",\"pc\":\"0x%08x\",\"raison\":%u,\"elf\":\"%.16s\",\"abimee\":%s,\"pile\":[", r->exc_task, (unsigned)r->exc_pc,
      (unsigned)r->ex_info.exc_cause, (const char*)r->app_elf_sha256, r->exc_bt_info.corrupted ? "true" : "false");
    s += j;
    for (uint32_t i = 0; i < r->exc_bt_info.depth && i < 16; i++) { snprintf(j, sizeof j, "%s\"0x%08x\"", i ? "," : "", (unsigned)r->exc_bt_info.bt[i]); s += j; }
    s += "]}";
  } else s += "null";
  free(r);
  return s + "}";
}
// GET /panne/image : la trace entière (toutes les tâches), à lire avec esp-coredump
void image(WebServer& w) {
  size_t ou = 0, n = 0;
  if (esp_core_dump_image_get(&ou, &n) != ESP_OK || !n) { w.send(404, "text/plain", "pas de trace"); return; }
  uint8_t b[512];
  w.setContentLength(n);
  w.send(200, "application/octet-stream", "");
  for (size_t k = 0; k < n; k += sizeof b) {
    size_t m = min(sizeof b, n - k);
    if (esp_flash_read(nullptr, b, ou + k, m) != ESP_OK) break;
    w.sendContent((const char*)b, m);
  }
}
}  // namespace panne
