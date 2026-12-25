// =====================================================================
//  Claudy : les PIÈCES DU 19 DÉCEMBRE, prêtes avant leur arrivée
//    - son : 2 amplis MAX98357A en parallèle (tête + torse), I2S
//    - micros INMP441 (déjà là) : niveau gauche / droite
//    - LED WS2812B par zone : auréole, torse, socle gauche, socle droit
//    - MPU6050 (GY-521) dans le torse, sur le même bus I2C que la PCA
//
//  Rien de tout ça ne gêne si la pièce n'est pas branchée : la page dit
//  juste « absent ». Les servos MF90 n'ont besoin de rien de nouveau :
//  ils se règlent dans « Régler les moteurs » comme les MG90S.
//
//  Câblage (docs/cablage_pieces_19dec.md) :
//    son   : BCLK GPIO 15, LRC GPIO 16, DIN GPIO 17, VIN 5 V, GND
//    micro : SCK GPIO 12, WS GPIO 13, SD GPIO 14, VDD 3,3 V (L/R : gauche->GND, droit->3,3 V)
//    LED   : DIN GPIO 18 (fil court vers l'auréole), 5 V + GND de l'alim (pas de l'USB)
//    MPU   : désormais sur l'ESP du corps (SDA 21, SCL 22), VCC 3,3 V, GND, adresse 0x68 — pas encore programmé
//
//  Adresses web (toutes avec Access-Control-Allow-Origin, pour l'appli iPhone) :
//    /pieces                         état de tout en JSON
//    /son?c=bip|gamme|coucou|balayage|alarme|court|stop   /son?c=note&f=440&ms=500   /son?c=vol&v=0..100
//    /micro?on=1                     écoute les micros (niveaux dans /pieces)
//    /led?z=0..3&e=0..12&c=ff8800     effet + couleur d'une zone (z=-1 : toutes)
//    /led?lum=0..255   /led?n=17,50,14,14   /led?compte=k (-1 = fin)   /led?sauver=1
//    /mpu?c=zero  /mpu?c=reagir&on=1
// =====================================================================
#pragma once
#include <driver/i2s.h>
#include <FastLED.h>
#include <esp_rom_gpio.h>
#include <soc/gpio_sig_map.h>
#include <soc/io_mux_reg.h>
#include <soc/gpio_periph.h>

// ------------------------------------------------------------------ SON
namespace son {
const int PIN_BCLK = 15, PIN_LRC = 16, PIN_DIN = 17;
const int TAUX = 16000;                  // 16 kHz : celui des bruitages (sons/fabriquer_sons.py)
struct Note { uint16_t f, ms; int16_t fic; };   // fic >= 0 : bruitage n° fic du paquet (bruitages.h)
QueueHandle_t file = nullptr;
volatile uint8_t volume = 35;            // % (le HP de 3 W tient, mais ça va vite fort)
volatile bool joue = false, couper = false;
bool ok = false;
String dernier = "";
// lecture d'un bruitage : fournie par bruitages.h (lit le paquet dans la mémoire flash)
size_t (*lireFichier)(int fic, uint32_t pos, uint8_t* dst, size_t n) = nullptr;
uint32_t (*tailleFichier)(int fic) = nullptr;

static const int16_t PAS_IMA[89] = {7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
  107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166,
  1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493,
  10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
static const int8_t IDX_IMA[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};

static int16_t buf[256 * 2];
static int nbuf = 0;
// Force de tout ce qui sort du haut-parleur (0..255), pour les LED : rapportée au plus fort entendu, donc
// pareille quel que soit le volume choisi. La voix a sa propre mesure, plus fine (niveau, plus bas).
volatile uint8_t force = 0;
static int32_t crete = 0;
static float creteMax = 1;
static void mesurerForce() {
  creteMax = max((float)crete, max(creteMax * 0.997f, 60.0f));
  force = (uint8_t)(255 * min(1.0f, crete / creteMax));
  crete = 0;
}
static void pousser(int16_t s) {                       // même son sur les 2 voies (amplis en mono)
  buf[2 * nbuf] = buf[2 * nbuf + 1] = s;
  int32_t a = s < 0 ? -(int32_t)s : s; if (a > crete) crete = a;
  if (++nbuf == 256) { size_t e; mesurerForce(); i2s_write(I2S_NUM_0, buf, sizeof buf, &e, portMAX_DELAY); nbuf = 0; }
}
// Volume de la voix en ce moment (0..255) : la bouche s'ouvre avec (mimiques.h). Mesuré sur le son d'origine,
// par rapport au plus fort de la phrase : la bouche bouge pareil quel que soit le volume choisi.
volatile bool parle = false;
volatile uint8_t niveau = 0;
static float voixMax = 0;
static void debutVoix() { voixMax = 2500; niveau = 0; parle = true; }
static void finVoix() { niveau = 0; parle = false; }
static void mesurerVoix(const int16_t* e, size_t n) {
  float s = 0;
  for (size_t i = 0; i < n; i++) s += (float)e[i] * e[i];
  s = n ? sqrtf(s / n) : 0;
  voixMax = max(s, voixMax * 0.997f);
  float x = (s / voixMax - 0.03f) / 0.62f;
  niveau = x <= 0 ? 0 : x >= 1 ? 255 : (uint8_t)(255 * powf(x, 0.7f));
}
static void vider() { if (nbuf) { size_t e; i2s_write(I2S_NUM_0, buf, nbuf * 4, &e, portMAX_DELAY); nbuf = 0; } }

// Fichier « CLA2 » : en-tête (CLA2, taux, nb) puis morceaux : 0x00 + n = n échantillons de silence,
// 0x01 + n = n échantillons en IMA ADPCM 4 bits (l'état repart de zéro à chaque morceau),
// 0x02 + n = n échantillons PCM 16 bits sans compression (22 déc. : plus de souffle ni de grain).
static void jouerFichier(int fic) {
  if (!lireFichier || !tailleFichier) return;
  uint32_t taille = tailleFichier(fic), pos = 12;
  uint8_t tete[12];
  if (taille < 12 || lireFichier(fic, 0, tete, 12) != 12 || memcmp(tete, "CLA2", 4)) return;
  uint32_t taux; memcpy(&taux, tete + 4, 4);
  const int fois = (taux > 0 && taux <= TAUX / 2) ? 2 : 1;   // fichiers à 8 kHz (voix) : chaque échantillon doublé
  int32_t avant = 0;
  static uint8_t lu[512];
  int32_t gain = (int32_t)(65536.0f * (volume / 100.0f) * (volume / 100.0f));
  while (pos + 3 <= taille && !couper) {
    uint8_t m[3]; lireFichier(fic, pos, m, 3); pos += 3;
    uint32_t n = m[1] | (m[2] << 8);
    if (m[0] == 0) { for (uint32_t i = 0; i < n * fois && !couper; i++) pousser(0); avant = 0; continue; }
    if (m[0] == 2) {
      static int16_t ech[256];
      for (uint32_t k = 0; k < n && !couper;) {
        size_t a = min<uint32_t>(256, n - k);
        if (lireFichier(fic, pos, (uint8_t*)ech, a * 2) != a * 2) return;
        pos += a * 2; k += a;
        for (size_t j = 0; j < a; j++) {
          int32_t v = (ech[j] * (int64_t)gain) >> 16;
          if (fois == 2) pousser((int16_t)((avant + v) / 2));
          pousser((int16_t)v); avant = v;
        }
      }
      continue;
    }
    int32_t pred = 0; int idx = 0; uint32_t k = 0;
    while (k < n && !couper) {
      size_t a = min<uint32_t>(sizeof lu, (n - k + 1) / 2);
      a = lireFichier(fic, pos, lu, a); if (!a) return; pos += a;
      for (size_t j = 0; j < a; j++) for (int h = 0; h < 2 && k < n; h++, k++) {
        int c = h ? lu[j] >> 4 : lu[j] & 15, pas = PAS_IMA[idx], d = pas >> 3;
        if (c & 4) d += pas; if (c & 2) d += pas >> 1; if (c & 1) d += pas >> 2;
        pred += (c & 8) ? -d : d; pred = constrain(pred, -32768, 32767);
        idx = constrain(idx + IDX_IMA[c], 0, 88);
        int32_t v = (pred * gain) >> 16;
        if (fois == 2) pousser((int16_t)((avant + v) / 2));     // point du milieu : son plus doux qu'un simple doublement
        pousser((int16_t)v); avant = v;
      }
    }
  }
}

// Son sans compression (PCM 16 bits mono, reçu par POST /bruit/pcm, gardé en PSRAM) : joué à son propre taux
int16_t* pcm = nullptr;
volatile uint32_t pcmN = 0, pcmTaux = 0;
static void jouerPcm() {
  if (!pcm || !pcmN || !pcmTaux) return;
  int32_t gain = (int32_t)(65536.0f * (volume / 100.0f) * (volume / 100.0f));
  i2s_set_sample_rates(I2S_NUM_0, pcmTaux);
  debutVoix();
  const uint32_t bloc = max<uint32_t>(1, pcmTaux / 45);          // ~22 ms
  for (uint32_t k = 0; k < pcmN && !couper; k++) {
    if (k % bloc == 0) mesurerVoix(pcm + k, min<uint32_t>(bloc, pcmN - k));
    pousser((int16_t)((pcm[k] * (int64_t)gain) >> 16));
  }
  finVoix();
  for (int k = 0; k < 6 * 256; k++) pousser(0);        // vide le DMA avant de remettre le taux des bruitages
  vider();
  i2s_set_sample_rates(I2S_NUM_0, TAUX);
}

// Phrase sans compression rangée en flash (bruitages.h) : PCM 16 bits mono
bool (*lireVoix)(int v, uint32_t pos, void* dst, size_t n) = nullptr;
bool (*infoVoix)(int v, uint32_t& taux, uint32_t& nb) = nullptr;
const int FIC_VOIX = 1000;               // fic = FIC_VOIX + n° de la phrase
const int FIC_REPLIQUE = 2000;           // fic = FIC_REPLIQUE + n° de l'extrait de film (repliques.h, MP3)
void (*jouerReplique)(int r) = nullptr;
static void jouerVoix(int v) {
  uint32_t taux, nb;
  if (!infoVoix || !infoVoix(v, taux, nb)) return;
  static int16_t lu[512];
  int32_t gain = (int32_t)(65536.0f * (volume / 100.0f) * (volume / 100.0f));
  i2s_set_sample_rates(I2S_NUM_0, taux);
  debutVoix();
  for (uint32_t k = 0; k < nb && !couper;) {
    size_t a = min<uint32_t>(512, nb - k);
    if (!lireVoix(v, k * 2, lu, a * 2)) break;
    mesurerVoix(lu, a);
    for (size_t j = 0; j < a; j++) pousser((int16_t)((lu[j] * (int64_t)gain) >> 16));
    k += a;
  }
  finVoix();
  for (int k = 0; k < 6 * 256; k++) pousser(0);
  vider();
  i2s_set_sample_rates(I2S_NUM_0, TAUX);
}

void tache(void*) {
  float phase = 0;
  for (;;) {
    Note n;
    if (xQueueReceive(file, &n, portMAX_DELAY) != pdTRUE) continue;
    joue = true;
    if (n.fic >= FIC_REPLIQUE) { if (jouerReplique) jouerReplique(n.fic - FIC_REPLIQUE); }
    else if (n.fic >= FIC_VOIX) jouerVoix(n.fic - FIC_VOIX);
    else if (n.fic >= 0) jouerFichier(n.fic);
    else if (n.fic == -2) jouerPcm();
    else {
      uint32_t total = (uint32_t)n.ms * TAUX / 1000, rampe = TAUX / 250;   // 4 ms d'attaque / fin : pas de clic
      float amp = 32000.0f * (volume / 100.0f) * (volume / 100.0f);
      for (uint32_t t = 0; t < total && !couper; t++) {
        float env = 1;
        if (t < rampe) env = (float)t / rampe;
        else if (total - t < rampe) env = (float)(total - t) / rampe;
        pousser(n.f ? (int16_t)(sinf(phase) * amp * env) : 0);
        phase += 2 * PI * n.f / TAUX; if (phase > 2 * PI) phase -= 2 * PI;
      }
    }
    // Fin du son : i2s_write rend la main alors que les 96 dernières ms (6 x 256 points) attendent encore d'être jouées.
    // On pousse du silence derrière, sinon l'effacement ci-dessous les avale (un « pop » de 60 ms ne s'entendait pas).
    for (int k = 0; k < 6 * 256 && !couper && !uxQueueMessagesWaiting(file); k++) pousser(0);
    vider();
    if (couper) { xQueueReset(file); couper = false; }
    if (!uxQueueMessagesWaiting(file)) { i2s_zero_dma_buffer(I2S_NUM_0); joue = false; force = 0; }
  }
}

bool demarrer() {
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  c.sample_rate = TAUX;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.dma_buf_count = 6; c.dma_buf_len = 256;
  c.tx_desc_auto_clear = true;
  i2s_pin_config_t p = {};
  p.mck_io_num = I2S_PIN_NO_CHANGE;
  p.bck_io_num = PIN_BCLK; p.ws_io_num = PIN_LRC; p.data_out_num = PIN_DIN; p.data_in_num = I2S_PIN_NO_CHANGE;
  ok = i2s_driver_install(I2S_NUM_0, &c, 0, nullptr) == ESP_OK && i2s_set_pin(I2S_NUM_0, &p) == ESP_OK;
  if (!ok) return false;
  i2s_zero_dma_buffer(I2S_NUM_0);
  file = xQueueCreate(64, sizeof(Note));
  xTaskCreatePinnedToCore(tache, "son", 7168, nullptr, 2, nullptr, 0);
  return true;
}
void note(uint16_t f, uint16_t ms) { if (ok) { Note n = {f, ms, -1}; xQueueSend(file, &n, 0); } }
void fichier(int fic) { if (ok && fic >= 0) { Note n = {0, 0, (int16_t)fic}; xQueueSend(file, &n, 0); } }
void jouerSonPcm() { if (ok) { Note n = {0, 0, -2}; xQueueSend(file, &n, 0); } }
void stop() {
  if (!ok || !joue) return;
  couper = true;
  for (uint32_t t = millis(); couper && millis() - t < 80;) delay(2);   // attend que la tâche ait vidé la file
}
void jouer(const String& c) {
  if (!ok) return;
  stop();
  dernier = c;
  if (c == "bip") note(1000, 300);
  else if (c == "gamme") { const uint16_t g[] = {523, 587, 659, 698, 784, 880, 988, 1047}; for (uint16_t f : g) { note(f, 220); note(0, 30); } }
  else if (c == "coucou") { note(784, 140); note(0, 40); note(1047, 140); note(0, 40); note(1319, 320); }   // petit « tadaa » à lui
  else if (c == "balayage") { for (int f = 150; f <= 6000; f = f * 112 / 100) note(f, 60); }        // du grave à l'aigu : le HP grésille où ?
  else if (c == "alarme") { for (int i = 0; i < 4; i++) { note(880, 250); note(660, 250); } }
  else if (c == "court") { note(440, 150); note(0, 100); note(440, 150); }                           // 2 bips graves = test court
}
}  // namespace son

// ------------------------------------------------------------------ MICROS (INMP441, déjà achetés)
namespace micro {
const int PIN_SCK = 12, PIN_WS = 13, PIN_SD = 14;
bool on = false, ok = false;
float niveau[2] = {0, 0};                 // 0..100, gauche / droite
void allumer(bool v) {
  if (v == on) return;
  if (v) {
    i2s_config_t c = {};
    c.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
    c.sample_rate = 16000;
    c.bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT;
    c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    c.dma_buf_count = 4; c.dma_buf_len = 256;
    i2s_pin_config_t p = {};
    p.mck_io_num = I2S_PIN_NO_CHANGE;
    p.bck_io_num = PIN_SCK; p.ws_io_num = PIN_WS; p.data_out_num = I2S_PIN_NO_CHANGE; p.data_in_num = PIN_SD;
    ok = i2s_driver_install(I2S_NUM_1, &c, 0, nullptr) == ESP_OK && i2s_set_pin(I2S_NUM_1, &p) == ESP_OK;
    on = ok;
  } else {
    i2s_driver_uninstall(I2S_NUM_1); on = false; niveau[0] = niveau[1] = 0;
  }
}
void boucle() {
  static uint32_t t = 0;
  if (!on || millis() - t < 80) return;
  t = millis();
  static int32_t buf[512];
  size_t lu = 0;
  if (i2s_read(I2S_NUM_1, buf, sizeof buf, &lu, 0) != ESP_OK || !lu) return;
  int n = lu / 8;                          // paires gauche/droite
  for (int v = 0; v < 2; v++) {
    double s = 0, m = 0;
    for (int i = 0; i < n; i++) m += buf[2 * i + v] >> 8;
    m /= n;                                 // on retire le continu
    for (int i = 0; i < n; i++) { double x = (buf[2 * i + v] >> 8) - m; s += x * x; }
    float db = 20 * log10f(sqrtf(s / n) / 8388608.0f + 1e-9f);          // dB sous le maximum
    float l = constrain((db + 75) * 100 / 60, 0, 100);                   // -75 dB = 0, -15 dB = 100
    niveau[v] = niveau[v] * 0.5f + l * 0.5f;
  }
}
}  // namespace micro

// Sonde : le 2e port I2S relit, en esclave, ce qui sort vraiment sur les broches 15/16/17 (sans rien débrancher)
namespace sonde {
uint8_t* d = nullptr;
volatile uint32_t n = 0;
volatile bool encours = false;
uint32_t voulu = 0;
const uint32_t MAXI = 1200000;
void tache(void*) {
  while (n < voulu) {
    size_t lu = 0;
    if (i2s_read(I2S_NUM_1, d + n, min<uint32_t>(4096, voulu - n), &lu, pdMS_TO_TICKS(300)) != ESP_OK || !lu) break;
    n += lu;
  }
  i2s_driver_uninstall(I2S_NUM_1);
  encours = false; vTaskDelete(nullptr);
}
bool lancer(uint32_t octets, uint32_t taux) {
  if (encours) return false;
  micro::allumer(false);
  if (!d) d = (uint8_t*)ps_malloc(MAXI);
  if (!d) return false;
  i2s_config_t c = {};
  c.mode = (i2s_mode_t)(I2S_MODE_SLAVE | I2S_MODE_RX);
  c.sample_rate = taux;
  c.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  c.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  c.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  c.dma_buf_count = 16; c.dma_buf_len = 512;
  if (i2s_driver_install(I2S_NUM_1, &c, 0, nullptr) != ESP_OK) return false;
  const int br[3] = {son::PIN_BCLK, son::PIN_LRC, son::PIN_DIN}, sg[3] = {I2S1I_BCK_IN_IDX, I2S1I_WS_IN_IDX, I2S1I_SD_IN_IDX};
  for (int k = 0; k < 3; k++) { PIN_INPUT_ENABLE(GPIO_PIN_MUX_REG[br[k]]); esp_rom_gpio_connect_in_signal(br[k], sg[k], false); }
  n = 0; voulu = min(octets, MAXI) & ~4095u; encours = true;
  if (xTaskCreatePinnedToCore(tache, "sonde", 4096, nullptr, 3, nullptr, 1) != pdPASS) { i2s_driver_uninstall(I2S_NUM_1); encours = false; return false; }
  return true;
}
}  // namespace sonde

// ------------------------------------------------------------------ LED PAR ZONE
namespace led {
const int PIN = 18, MAX = 150;
const int NZ = 4;
const char* NOMS[NZ] = {"Auréole", "Torse", "Socle avant", "Socle (reste)"};
// 16 déc. : l'auréole (zone 0) reste ici sur le GPIO 18 ; torse et socle (zones 1..3) sont sur
// l'ESP du corps (GPIO 23) : le cerveau lui envoie leurs réglages (envoyerCorps()).
enum { ETEINT, FIXE, RESPIRE, ARC, CHENILLARD, SCINTILLE, VIVANT, FLAMMES, OCEAN, AURORE, COMETES, ETOILES, COEUR, NB_EFFETS };   // VIVANT et la suite : claudy_lumieres.h
struct Zone { uint8_t n, effet; uint32_t couleur; };
struct Reglages { uint32_t version; Zone z[NZ]; uint8_t lum; };
const uint32_t VERSION = 0xC1A0E001;
// ordre de la chaîne (README) : cerveau -> auréole -> (cou) -> torse -> socle gauche -> socle droit
Reglages r = {VERSION, {{17, FIXE, 0x00A0FF}, {50, RESPIRE, 0xFF2D6F}, {32, ARC, 0xFFFFFF}, {0, ARC, 0xFFFFFF}}, 60};
CRGB leds[MAX];
int compte = -1;                          // test : seule la LED n° compte s'allume
bool change = true;
bool pendantSon = false;                  // false : l'auréole se fige pendant qu'il parle (grésillement à 25 ms, 22 déc.)

lumieres::Monde monde;                    // la voix, les gens, les jeux : pour l'auréole, et envoyé au corps
uint8_t evt = 0, evtSeq = 0;              // dernier bruit d'un jeu tactile (jeux_tactiles.h)
void evenement(uint8_t s) { evt = s; evtSeq++; }

int total() { int t = 0; for (auto& z : r.z) t += z.n; return min(t, MAX); }
void charger() {
  Reglages l;
  if (prefs.getBytes("leds", &l, sizeof l) == sizeof l && l.version == VERSION) r = l;
  if (!prefs.getBool("lumviv", false)) {    // 20 déc. : une fois, toutes les zones passent en « Vivant »
    for (auto& z : r.z) z.effet = VIVANT;
    prefs.putBytes("leds", &r, sizeof r); prefs.putBool("lumviv", true);
  }
}
void sauver() { prefs.putBytes("leds", &r, sizeof r); journaliser("LED : réglages enregistrés"); }
void demarrer() {
  charger();
  FastLED.addLeds<WS2812B, PIN, GRB>(leds, MAX);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, 500);       // auréole seule : 0,5 A maxi (revue électrique 16 déc.)
  FastLED.setBrightness(min<uint8_t>(r.lum, 153));
  FastLED.clear(true);
}
void envoyerCorps() {                     // zones 1..3 -> ESP du corps (au changement, et 1 fois/s)
  static ClaudyLedsMsg avant = {};
  static uint32_t t = 0;
  if (!espnowOk) return;
  ClaudyLedsMsg m = {};
  m.magic = CLAUDY_LEDS_MAGIC; m.version = CLAUDY_CORPS_VERSION; m.lum = r.lum;
  m.compte = compte >= r.z[0].n ? compte - r.z[0].n : -1;
  for (int k = 0; k < CLAUDY_LEDS_NZ; k++) {
    const Zone& z = r.z[k + 1];
    const uint32_t c = majEnPause() ? 0x0028A0 : z.couleur;                  // mise à jour en cours : bleu, sans bouger
    m.n[k] = z.n; m.effet[k] = majEnPause() && z.effet != ETEINT ? (uint8_t)FIXE : z.effet;
    m.rgb[k][0] = c >> 16; m.rgb[k][1] = c >> 8; m.rgb[k][2] = c;
  }
  if (!memcmp(&m, &avant, sizeof m) && millis() - t < 1000) return;
  esp_now_send(DIFFUSION, (const uint8_t*)&m, sizeof m);
  avant = m; t = millis();
}
// Ce qui se passe, pour les LED (ClaudyAmbianceMsg) : 25 fois/s pendant un son, sinon 5 fois/s et à chaque changement
void envoyerAmbiance() {
  static ClaudyAmbianceMsg avant = {};
  static uint32_t te = 0;
  uint32_t t = millis();
  if (t - te < 20) return;
  ClaudyAmbianceMsg m = {};
  m.magic = CLAUDY_AMBIANCE_MAGIC; m.version = CLAUDY_CORPS_VERSION;
  m.drap = (son::parle ? AMB_PARLE : 0) | (son::joue ? AMB_SON : 0) | (bruit::trash ? AMB_TRASH : 0) | (partyEnCours() ? AMB_PARTY : 0) |
           (jeuEnCours() ? AMB_JEU : 0) | (personneLa() ? AMB_PERSONNE : 0);
  m.voix = son::parle ? son::niveau : (son::joue ? son::force : 0);
  m.distDm = personneLa() ? (uint8_t)constrain(personneDist() / 100, 0.0f, 255.0f) : 255;
  m.evt = evt; m.evtSeq = evtSeq; m.horloge = t;
  bool change = m.drap != avant.drap || m.evtSeq != avant.evtSeq;
  if (!change && t - te < (son::joue ? 40 : 200)) return;
  te = t; avant = m;
  lumieres::recuAmbiance(monde, m, t);
  if (espnowOk) esp_now_send(DIFFUSION, (const uint8_t*)&m, sizeof m);
}
void boucle() {
  static uint32_t t = 0;
  static bool fige = false;
  envoyerCorps();
  envoyerAmbiance();
  if (millis() - t < 25) return;
  bool figer = son::joue && !pendantSon && !(partyEnCours() && !son::parle) && compte < 0;   // 🎉 elle bouge avec les bruitages, pas pendant ses répliques
  if (figer && fige) return;                // une seule image au début du son, puis plus rien sur le fil
  fige = figer;
  t = millis();
  lumieres::avancer(monde, visageLum, t);
  bool anime = false, vivant = r.z[0].effet == VIVANT;
  fill_solid(leds, MAX, CRGB::Black);
  if (compte >= 0) {
    for (int i = 0; i < total(); i += 10) leds[i] = CRGB(40, 0, 0);    // repères rouges toutes les 10 LED
    if (compte < MAX) leds[compte] = CRGB(0, 255, 0);
  } else {
    int d = 0;
    for (int k = 0; k < NZ; k++) {
      Zone& z = r.z[k];
      CRGB c = CRGB(z.couleur);
      if (z.effet == VIVANT) {                // l'auréole suit le visage (seule la zone 0 est sur ce ruban)
        if (k == 0) {
          if (figer) lumieres::figee(leds, min<int>(z.n, MAX), monde);
          else lumieres::dessiner(leds, min<int>(z.n, MAX), lumieres::Z_AUREOLE, visageLum, monde, t);
        }
        anime = true; d += z.n; continue;
      }
      if (z.effet > VIVANT) {
        if (k == 0) lumieres::effetChoisi(leds, min<int>(z.n, MAX), lumieres::Z_AUREOLE, z.effet, c, monde, t);
        anime = true; d += z.n; continue;
      }
      for (int i = 0; i < z.n && d + i < MAX; i++) {
        CRGB& p = leds[d + i];
        switch (z.effet) {
          case FIXE: p = c; break;
          case RESPIRE: p = c; p.nscale8(40 + scale8(sin8(millis() / 12), 215)); anime = true; break;
          case ARC: p = CHSV((millis() / 15) + i * 256 / max<int>(z.n, 1), 255, 255); anime = true; break;
          case CHENILLARD: { int pos = (millis() / 60) % max<int>(z.n, 1); int e = (i - pos + z.n) % z.n; p = c; p.nscale8(e < 4 ? 255 - e * 60 : 0); anime = true; break; }
          case SCINTILLE: p = random8() < 20 ? c : CRGB(c).nscale8(25); anime = true; break;
          default: break;
        }
      }
      d += z.n;
    }
  }
  if (anime || change) {
    float lum = r.lum * (vivant && compte < 0 && !figer ? lumieres::elan(monde, t) : 1);
    FastLED.setBrightness((uint8_t)min<float>(lum, 153)); FastLED.show(); change = false;
  }
}
void eteindre() { for (auto& z : r.z) z.effet = ETEINT; compte = -1; change = true; }
}  // namespace led

// ------------------------------------------------------------------ MPU6050 (GY-521)
namespace mpu {
const uint8_t ADR = 0x68;
bool ok = false, reagir = false;
uint8_t id = 0;
float ax, ay, az, gx, gy, gz;            // g et °/s
float tangage = 0, roulis = 0;           // degrés, par rapport à la position « droit » enregistrée
float incl = 0;                          // inclinaison totale (degrés), quel que soit le sens
// 19 déc. : la carte est DEBOUT dans la fente du torse (pas à plat) -> on n'utilise plus l'axe Z.
// « Zéro » enregistre la direction de la pesanteur quand Claudy est droit (vecteur haut) + le biais du gyro ;
// les angles sont mesurés par rapport à ce vecteur : marche quelle que soit la façon dont la carte est posée.
float hx = 0, hy = 0, hz = 1;            // vecteur « haut » (unitaire) dans les axes de la carte
float bx = 0, by = 0, bz = 0;            // biais du gyro (°/s)
bool refOk = false;                      // pas de zéro enregistré : on prend la 1re mesure (Claudy supposé droit)
float fx = 0, fy = 0, fz = 1;            // pesanteur filtrée
uint32_t secousses = 0, secousseMs = 0;
bool couche = false;

void chargerZero() {
  float r[6];
  refOk = prefs.getBytes("mpuH", r, sizeof r) == sizeof r;
  if (refOk) { hx = r[0]; hy = r[1]; hz = r[2]; bx = r[3]; by = r[4]; bz = r[5]; }
}
// 16 déc. : le MPU6050 est sur l'ESP du corps (SDA 21 / SCL 22) ; il envoie ses mesures 50 fois/s.
bool chercher() {
  bool avant = ok;
  ok = mpuDistant.ok && pcaOk;      // pcaOk = ESP du corps entendu
  id = mpuDistant.id;
  if (ok && !avant) { chargerZero(); journaliser("MPU6050 trouvé sur l'ESP du corps (puce 0x" + String(id, HEX) + ")" + (refOk ? "" : " : pas encore de zéro, appuie sur « Claudy est droit »")); }
  return ok;
}
void zero() {
  float n = sqrtf(fx * fx + fy * fy + fz * fz); if (n < 0.3f) return;
  hx = fx / n; hy = fy / n; hz = fz / n; bx += gx; by += gy; bz += gz; refOk = true;
  float r[6] = {hx, hy, hz, bx, by, bz}; prefs.putBytes("mpuH", r, sizeof r);
  tangage = roulis = incl = 0;
  journaliser("MPU6050 : zéro enregistré (Claudy droit et immobile)");
}
void boucle() {
  static uint32_t t = 0, cherche = 0;
  if (!ok) { if (millis() - cherche > 1000) { cherche = millis(); chercher(); } return; }
  if (!mpuNouveau) {
    if (t && millis() - t > 2000) { ok = false; t = 0; journaliser("MPU6050 perdu (ESP du corps muet ?)"); }
    return;
  }
  mpuNouveau = false;
  if (!mpuDistant.ok) { ok = false; t = 0; journaliser("MPU6050 perdu"); return; }
  bool premier = !t; t = millis();
  int16_t v[7]; memcpy(v, (const void*)mpuDistant.v, sizeof v);
  ax = v[0] / 8192.0f; ay = v[1] / 8192.0f; az = v[2] / 8192.0f;
  gx = v[4] / 65.5f - bx; gy = v[5] / 65.5f - by; gz = v[6] / 65.5f - bz;
  const float k = premier ? 1.0f : 0.15f;                                   // filtre ~0,3 s (50 mesures/s)
  fx += k * (ax - fx); fy += k * (ay - fy); fz += k * (az - fz);
  if (!refOk && premier) { float n = sqrtf(ax * ax + ay * ay + az * az); if (n > 0.3f) { hx = ax / n; hy = ay / n; hz = az / n; } }
  // 2 axes horizontaux : l'axe de la carte le plus couché sert de 1er repère
  float ex = 0, ey = 0, ez = 0;
  if (fabsf(hx) <= fabsf(hy) && fabsf(hx) <= fabsf(hz)) ex = 1; else if (fabsf(hy) <= fabsf(hz)) ey = 1; else ez = 1;
  float d = ex * hx + ey * hy + ez * hz;
  float ux = ex - d * hx, uy = ey - d * hy, uz = ez - d * hz, un = sqrtf(ux * ux + uy * uy + uz * uz);
  ux /= un; uy /= un; uz /= un;
  float wx = hy * uz - hz * uy, wy = hz * ux - hx * uz, wz = hx * uy - hy * ux;   // w = haut × u
  float gh = fx * hx + fy * hy + fz * hz, gu = fx * ux + fy * uy + fz * uz, gw = fx * wx + fy * wy + fz * wz;
  tangage = atan2f(gu, gh) * 57.3f; roulis = atan2f(gw, gh) * 57.3f;
  float n = sqrtf(fx * fx + fy * fy + fz * fz);
  incl = n > 0.3f ? acosf(constrain(gh / n, -1.0f, 1.0f)) * 57.3f : 0;
  float g = sqrtf(ax * ax + ay * ay + az * az);
  if (fabsf(g - 1) > 0.7f && millis() - secousseMs > 800) {
    secousses++; secousseMs = millis();
    if (reagir) claudyEnvoyerAnimation(ANIM_TOURNIS);
  }
  bool c = incl > 55;
  if (c && !couche) { journaliser("MPU6050 : Claudy est couché !"); if (reagir) claudyEnvoyerHumeur(EXPR_SURPRIS); }
  couche = c;
}
}  // namespace mpu

// ------------------------------------------------------------------ branchements avec le programme
void piecesDemarrer() {
  son::volume = constrain((int)prefs.getUChar("vol", 35), 0, 100);       // volume gardé dans la carte
  journaliser(son::demarrer() ? "son prêt (BCLK 15, LRC 16, DIN 17)" : "son : I2S impossible");
  led::demarrer();
  journaliser("LED : auréole sur GPIO 18 (" + String(led::r.z[0].n) + "), torse + socle sur l'ESP du corps");
  journaliser("MPU6050 : attendu sur l'ESP du corps (SDA 21 / SCL 22)");
}
void piecesBoucle() { micro::boucle(); led::boucle(); mpu::boucle(); }
void piecesStop() { son::stop(); }

String jsonPieces() {
  String s = "{\"son\":{\"ok\":"; s += son::ok ? "true" : "false";
  s += ",\"joue\":"; s += son::joue ? "true" : "false";
  s += ",\"vol\":" + String(son::volume) + "}";
  s += ",\"micro\":{\"on\":"; s += micro::on ? "true" : "false";
  s += ",\"g\":" + String(micro::niveau[0], 0) + ",\"d\":" + String(micro::niveau[1], 0) + "}";
  s += ",\"led\":{\"lum\":" + String(led::r.lum) + ",\"total\":" + String(led::total()) + ",\"compte\":" + String(led::compte) + ",\"zones\":[";
  for (int k = 0; k < led::NZ; k++) {
    char c[8]; snprintf(c, sizeof c, "%06lx", (unsigned long)led::r.z[k].couleur);
    if (k) s += ",";
    s += "{\"nom\":\"" + String(led::NOMS[k]) + "\",\"n\":" + led::r.z[k].n + ",\"e\":" + led::r.z[k].effet + ",\"c\":\"" + c + "\"}";
  }
  s += "]},\"mpu\":{\"ok\":"; s += mpu::ok ? "true" : "false";
  s += ",\"id\":" + String(mpu::id) + ",\"t\":" + String(mpu::tangage, 1) + ",\"r\":" + String(mpu::roulis, 1);
  s += ",\"ax\":" + String(mpu::ax, 2) + ",\"ay\":" + String(mpu::ay, 2) + ",\"az\":" + String(mpu::az, 2);
  s += ",\"gz\":" + String(mpu::gz, 0) + ",\"sec\":" + String(mpu::secousses);
  s += ",\"incl\":" + String(mpu::incl, 1) + ",\"zero\":" + (mpu::refOk ? "true" : "false");
  s += ",\"couche\":"; s += mpu::couche ? "true" : "false";
  s += ",\"reagir\":"; s += mpu::reagir ? "true" : "false";
  s += "}}";
  return s;
}

void piecesRepondre() { serveur.sendHeader("Access-Control-Allow-Origin", "*"); serveur.send(200, "application/json", jsonPieces()); }
void piecesRoutes() {
  serveur.on("/pieces", piecesRepondre);
  serveur.on("/son", [] {
    String c = serveur.arg("c");
    if (c == "stop") son::stop();
    else if (c == "vol") { son::volume = constrain((int)arg("v", 35), 0, 100); prefs.putUChar("vol", son::volume); }
    else if (c == "note") { son::stop(); son::note(constrain((int)arg("f", 440), 0, 12000), constrain((int)arg("ms", 300), 10, 5000)); }
    else son::jouer(c);
    piecesRepondre();
  });
  serveur.on("/micro", [] { micro::allumer(arg("on", 1) > 0); piecesRepondre(); });
  serveur.on("/sonde", [] {                        // ?ms= : écoute les broches de l'ampli ; ?lire=1 : renvoie les octets
    if (serveur.hasArg("lire")) {
      if (sonde::encours || !sonde::n) { serveur.send(409, "text/plain", "rien"); return; }
      serveur.setContentLength(sonde::n); serveur.send(200, "application/octet-stream", "");
      for (uint32_t p = 0; p < sonde::n; p += 8192) serveur.sendContent((const char*)sonde::d + p, min<uint32_t>(8192, sonde::n - p));
      return;
    }
    if (serveur.hasArg("force")) for (int b : {son::PIN_BCLK, son::PIN_LRC, son::PIN_DIN}) gpio_set_drive_capability((gpio_num_t)b, (gpio_drive_cap_t)constrain((int)arg("force", 2), 0, 3));
    if (serveur.hasArg("forceled")) gpio_set_drive_capability((gpio_num_t)led::PIN, (gpio_drive_cap_t)constrain((int)arg("forceled", 2), 0, 3));
    bool bon = !serveur.hasArg("ms") || sonde::lancer((uint32_t)arg("ms", 1000) * 192, 48000);
    serveur.send(bon ? 200 : 500, "text/plain", String(bon ? "ok " : "raté ") + String(sonde::n));
  });
  serveur.on("/led", [] {
    if (serveur.hasArg("son")) led::pendantSon = arg("son", 0) > 0;
    if (serveur.hasArg("lum")) led::r.lum = constrain((int)arg("lum", 60), 0, 255);
    if (serveur.hasArg("n")) {                     // n=17,50,14,14
      String t = serveur.arg("n") + ","; int k = 0, d = 0;
      for (unsigned int i = 0; i < t.length() && k < led::NZ; i++) if (t[i] == ',') { led::r.z[k++].n = constrain(t.substring(d, i).toInt(), 0, 144); d = i + 1; }
    }
    if (serveur.hasArg("z")) {
      int z = (int)arg("z", -1);
      for (int k = 0; k < led::NZ; k++) if (z < 0 || z == k) {
        if (serveur.hasArg("e")) led::r.z[k].effet = constrain((int)arg("e", 1), 0, led::NB_EFFETS - 1);
        if (serveur.hasArg("c")) led::r.z[k].couleur = strtoul(serveur.arg("c").c_str(), nullptr, 16) & 0xFFFFFF;
      }
      led::compte = -1;
    }
    if (serveur.hasArg("compte")) led::compte = constrain((int)arg("compte", -1), -1, led::MAX - 1);
    if (serveur.hasArg("sauver")) led::sauver();
    led::change = true;
    piecesRepondre();
  });
  serveur.on("/mpu", [] {
    String c = serveur.arg("c");
    if (c == "zero" && mpu::ok) mpu::zero();
    else if (c == "reagir") mpu::reagir = arg("on", 1) > 0;
    else if (c == "chercher") mpu::chercher();
    piecesRepondre();
  });
}
