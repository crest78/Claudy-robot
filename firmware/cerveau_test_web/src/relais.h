// =====================================================================
//  relais.h — passe-plat TCP (24 déc.) : ce qui entre par une porte ressort vers une seule adresse, octet pour octet.
//
//  Pourquoi : quand le cerveau est sur le partage de connexion de l'iPhone, lui seul a Internet. La caméra reste sur
//  « Claudy robot » et passe par ici pour joindre Gemini (le chiffrement va de la caméra à Google : le cerveau ne lit
//  rien). Le cœur 2.0.17 ne sait pas faire routeur (IP_FORWARD absent), d'où ce relais.
//
//  Sockets simples, sans rien d'Arduino : test/test_relais.cpp le fait tourner sur un PC.
// =====================================================================
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netdb.h>
// Piège (24 déc.) : ces fichiers redéfinissent INADDR_NONE, qui vaut 0.0.0.0 (« demande une adresse à la box ») dans
// Arduino, en 255.255.255.255. Le cerveau entrait sur la box avec cette fausse adresse et devenait introuvable.
#ifdef ARDUINO
#undef INADDR_NONE
#endif

namespace relais {
const int N_PAIRES = 4;                  // 16 sockets en tout sur l'ESP32 : 3 portes + 4 x 2, le reste (5) pour l'appli
const int BASE = 2;                      // porte de la base roulante : une place lui est gardée, le STOP n'attend pas une photo
const uint32_t MUET_MS = 1500;           // Safari ouvre des liaisons d'avance sans rien dire : celles de la base laissent leur place
const uint32_t FIL_MS = 3000;            // une liaison de la base ouverte depuis 3 s et qui parle : le fil du joystick (sa page est finie avant)
const int TAMPON = 2048;
const uint32_t PARTI_MS = 5000;          // le visiteur est parti avant sa réponse : on garde la liaison 5 s au plus
const uint32_t OUBLI_MS = 100000;        // rien depuis 100 s : on ferme (Gemini répond en 90 s au plus)

struct Porte {
  const char* hote; uint16_t vers;       // où ça va
  uint16_t port;                         // où on écoute
  uint32_t ip;                           // sur quelle adresse on écoute (ordre réseau), 0 = toutes
  int s;
  volatile uint32_t* connu;              // adresse déjà trouvée (ordre réseau) : demander un nom à Internet peut durer des secondes,
};                                       // et pendant ce temps le relais ne passerait plus les ordres du joystick
struct Paire {
  int s[2];                              // 0 = celui qui est venu, 1 = là où il va ; -1 = libre
  uint8_t* t[2];                         // t[k] : lu sur s[k], à écrire sur l'autre
  int n[2], fait[2];
  bool fin[2];                           // s[k] n'enverra plus rien
  bool attend;                           // connexion vers s[1] en cours
  uint8_t porte; bool parle, repondu;    // par où il est entré ; a-t-il parlé, lui a-t-on répondu
  bool dehors;                           // passe par Internet (compte dans la 5G)
  uint32_t ms, ouvert;
};
struct Etat { Porte p[3]; Paire paires[N_PAIRES]; uint32_t octets = 0, faits = 0, rates = 0; volatile int enCours = 0; };   // octets : ceux d'Internet seulement (porte 0)

inline void nonBloquant(int s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }

inline int connecter(const char* hote, uint16_t port, bool& attend, volatile uint32_t* connu = nullptr, bool chercher = true) {
  struct sockaddr_in a; memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  if (chercher) {
    struct addrinfo h, *r = nullptr;
    memset(&h, 0, sizeof h); h.ai_family = AF_INET; h.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(hote, nullptr, &h, &r) != 0 || !r) return -1;
    a = *(struct sockaddr_in*)r->ai_addr;
    freeaddrinfo(r);
    if (connu) *connu = a.sin_addr.s_addr;
  } else if (!(a.sin_addr.s_addr = *connu)) return -1;
  a.sin_port = htons(port);
  int s = socket(AF_INET, SOCK_STREAM, 0);
  if (s < 0) return -1;
  nonBloquant(s);
  int c = connect(s, (struct sockaddr*)&a, sizeof a);
  if (c != 0 && errno != EINPROGRESS) { close(s); return -1; }
  attend = c != 0;
  return s;
}

inline bool ouvrir(Porte& p) {
  p.s = socket(AF_INET, SOCK_STREAM, 0);
  if (p.s < 0) return false;
  int oui = 1; setsockopt(p.s, SOL_SOCKET, SO_REUSEADDR, &oui, sizeof oui);
  struct sockaddr_in a; memset(&a, 0, sizeof a);
  a.sin_family = AF_INET; a.sin_port = htons(p.port); a.sin_addr.s_addr = p.ip;
  if (bind(p.s, (struct sockaddr*)&a, sizeof a) != 0 || listen(p.s, 6) != 0) { close(p.s); p.s = -1; return false; }
  nonBloquant(p.s);
  return true;
}
inline void fermerPaire(Paire& q) {
  for (int k = 0; k < 2; k++) { if (q.s[k] >= 0) close(q.s[k]); q.s[k] = -1; free(q.t[k]); q.t[k] = nullptr; }
}
inline void vider(Etat& e) {             // à appeler une fois avant tout le reste
  for (Porte& p : e.p) p.s = -1;
  for (Paire& q : e.paires) { q.s[0] = q.s[1] = -1; q.t[0] = q.t[1] = nullptr; }
}
inline void fermer(Etat& e) {
  for (Porte& p : e.p) { if (p.s >= 0) close(p.s); p.s = -1; }
  for (Paire& q : e.paires) fermerPaire(q);
}

// Une place pour cette porte ? La base a toujours droit à la dernière (en plus du fil du joystick, gardé ouvert), et peut reprendre celle d'un muet.
inline Paire* place(Etat& e, int porte, uint32_t ms) {
  Paire *libre = nullptr, *muet = nullptr; int autres = 0, fil = 0;
  for (Paire& x : e.paires) {
    if (x.s[0] < 0) libre = &x;
    else if (x.porte != BASE) autres++;
    else if (x.parle && ms - x.ouvert > FIL_MS) fil = 1;
    else if (!x.parle && ms - x.ms > MUET_MS && (!muet || x.ms < muet->ms)) muet = &x;
  }
  if (porte != BASE) return autres < N_PAIRES - 1 - fil ? libre : nullptr;
  return libre ? libre : muet;
}
inline void accepter(Etat& e, int porte, uint32_t ms) {
  Porte& p = e.p[porte];
  Paire* q = place(e, porte, ms);
  if (!q) return;                        // plein : il attend son tour à la porte (6 au plus ; à 2, les suivants étaient refusés)
  int c = accept(p.s, nullptr, nullptr);
  if (c < 0) return;
  nonBloquant(c);
  if (q->s[0] >= 0) fermerPaire(*q);
  memset(q, 0, sizeof *q);
  q->s[0] = c; q->ms = ms; q->dehors = porte == 0; q->porte = porte;
  q->ouvert = ms;
  q->s[1] = connecter(p.hote, p.vers, q->attend, p.connu, !p.connu);
  if (q->s[1] >= 0) { q->t[0] = (uint8_t*)malloc(TAMPON); q->t[1] = (uint8_t*)malloc(TAMPON); }
  int un = 1; setsockopt(c, IPPROTO_TCP, TCP_NODELAY, &un, sizeof un);
  if (q->s[1] >= 0) setsockopt(q->s[1], IPPROTO_TCP, TCP_NODELAY, &un, sizeof un);
  if (q->s[1] < 0 || !q->t[0] || !q->t[1]) { e.rates++; fermerPaire(*q); return; }
  e.faits++;
}

// Un tour : attend au plus attenteMs qu'il se passe quelque chose, puis fait passer ce qui est prêt.
inline void tour(Etat& e, uint32_t ms, int attenteMs) {
  fd_set l, w; FD_ZERO(&l); FD_ZERO(&w);
  int haut = -1;
  auto veut = [&](int s, fd_set& f) { FD_SET(s, &f); if (s > haut) haut = s; };
  for (Paire& q : e.paires) {
    if (q.s[0] < 0) continue;
    if (q.attend) { veut(q.s[1], w); continue; }
    for (int k = 0; k < 2; k++) {
      if (q.n[k] > 0) veut(q.s[1 - k], w);                 // d'abord écrire ce qu'on a : pas de lecture d'avance
      else if (!q.fin[k]) veut(q.s[k], l);
    }
  }
  bool ouverte[3];
  for (int i = 0; i < 3; i++) { ouverte[i] = e.p[i].s >= 0 && place(e, i, ms); if (ouverte[i]) veut(e.p[i].s, l); }
  struct timeval tv = {attenteMs / 1000, (attenteMs % 1000) * 1000};
  if (haut < 0 || select(haut + 1, &l, &w, nullptr, &tv) <= 0) { FD_ZERO(&l); FD_ZERO(&w); }

  for (Paire& q : e.paires) {
    if (q.s[0] < 0) continue;
    bool casse = ms - q.ms > (q.fin[0] ? PARTI_MS : OUBLI_MS);
    if (q.attend) {
      if (FD_ISSET(q.s[1], &w)) {
        int err = 0; socklen_t t = sizeof err;
        getsockopt(q.s[1], SOL_SOCKET, SO_ERROR, &err, &t);
        if (err) casse = true; else { q.attend = false; q.ms = ms; }
      } else if (ms - q.ms > 8000) casse = true;
      if (casse) { e.rates++; fermerPaire(q); }
      continue;
    }
    for (int k = 0; k < 2 && !casse; k++) {
      if (q.n[k] == 0 && !q.fin[k] && FD_ISSET(q.s[k], &l)) {
        int n = recv(q.s[k], q.t[k], TAMPON, 0);
        if (n > 0) { q.n[k] = n; q.fait[k] = 0; q.ms = ms; (k ? q.repondu : q.parle) = true; if (q.dehors) e.octets += n; }
        else if (n == 0) q.fin[k] = true;
        else if (errno != EAGAIN && errno != EWOULDBLOCK) casse = true;
      }
      if (q.n[k] > 0 && !casse) {
        int n = send(q.s[1 - k], q.t[k] + q.fait[k], q.n[k], 0);
        if (n > 0) { q.fait[k] += n; q.n[k] -= n; q.ms = ms; }
        else if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) casse = true;
      }
    }
    // Celui d'en face a tout dit, ou le visiteur est reparti servi (la base attend ce départ pour passer au suivant), et
    // tout est transmis : on ferme les deux d'un coup. Pas de shutdown() : une liaison à moitié
    // fermée peut finir en TIME_WAIT alors qu'on la tient encore ; à court de places, lwIP la libère sans prévenir, et
    // notre close() la libère une 2e fois : plantage (27 déc., tcp_close -> tcp_free -> assert).
    if (casse || (q.n[1] == 0 && (q.fin[1] || (q.fin[0] && q.repondu && q.n[0] == 0)))) fermerPaire(q);
  }
  for (int i = 0; i < 3; i++) if (ouverte[i] && FD_ISSET(e.p[i].s, &l)) accepter(e, i, ms);
  int pris = 0;
  for (Paire& q : e.paires) if (q.s[0] >= 0) pris++;
  e.enCours = pris;
}
}  // namespace relais
