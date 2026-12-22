// pico (licence MIT, voir LICENCE.txt) adapté à l'ESP32-S3 : voir l'en-tête de pico.c
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define PICO_LARGEUR_MAX 320          // image la plus large acceptée
#define PICO_PYR1 (160 * 120)         // image réduite de moitié
#define PICO_PYR2 (80 * 60)           // et du quart
#define PICO_BRUTES_MAX 512           // détections avant regroupement

// à appeler avant : PICO_PYR1 + PICO_PYR2 octets de travail (PSRAM)
void pico_memoire(uint8_t* p);
// rcsq : 4 floats par détection (ligne, colonne, taille, note)
int find_objects(float rcsq[], int maxndetections, void* cascade, float angle, void* pixels, int nrows, int ncols,
                 int ldim, float scalefactor, float stridefactor, float minsize, float maxsize);
int cluster_detections(float rcsq[], int n);
extern const uint32_t pico_visages[];   // le modèle « visage de face » (core/facefinder, 210 Ko, en flash)
#ifdef __cplusplus
}
#endif
