// Essai du relais sur un PC : g++ -std=c++17 -pthread test/test_relais.cpp -o /tmp/tr && /tmp/tr
#include "../src/relais.h"
#include <signal.h>
#include <time.h>
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <string>
#include <thread>
#include <atomic>
#include <vector>
static uint32_t ms() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000 + t.tv_nsec / 1000000; }
static int client(int port) {
  int s = socket(AF_INET, SOCK_STREAM, 0); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  timeval tv{10, 0}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  return connect(s, (sockaddr*)&a, sizeof a) == 0 ? s : -1;
}
// envoie n octets, relit les n : l'écho doit être identique
static bool echo(int port, size_t n, int graine) {
  int s = client(port); if (s < 0) return false;
  std::string x(n, 0), r; for (size_t i = 0; i < n; i++) x[i] = (char)(i * 31 + graine + (i >> 8));
  std::thread e([&] { size_t d = 0; while (d < n) { ssize_t k = send(s, x.data() + d, n - d, 0); if (k <= 0) break; d += k; } });
  char b[5000]; ssize_t k; while (r.size() < n && (k = recv(s, b, sizeof b, 0)) > 0) r.append(b, k);
  e.join(); close(s); return r == x;
}
int main() {
  signal(SIGPIPE, SIG_IGN);
  int srv = socket(AF_INET, SOCK_STREAM, 0), oui = 1; setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &oui, sizeof oui);
  sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(28080); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  assert(!bind(srv, (sockaddr*)&a, sizeof a) && !listen(srv, 8));
  std::thread([&] { for (;;) { int c = accept(srv, 0, 0); std::thread([c] { char b[3000]; ssize_t k;
    while ((k = recv(c, b, sizeof b, 0)) > 0) { ssize_t d = 0; while (d < k) { ssize_t m = send(c, b + d, k - d, 0); if (m <= 0) break; d += m; } } close(c); }).detach(); } }).detach();
  relais::Etat e; relais::vider(e);
  e.p[0] = {"127.0.0.1", 28080, 28443, 0, -1};
  e.p[1] = {"127.0.0.1", 28099, 28081, 0, -1};            // personne au bout
  e.p[relais::BASE] = {"127.0.0.1", 28080, 28082, 0, -1};  // la base roulante
  assert(relais::ouvrir(e.p[0]) && relais::ouvrir(e.p[1]) && relais::ouvrir(e.p[2]));
  std::atomic<bool> fini{false};
  std::thread t([&] { while (!fini) relais::tour(e, ms(), 20); });
  assert(echo(28443, 10, 1)); puts("petit : ok");
  assert(echo(28443, 400000, 2)); puts("photo de 400 Ko aller-retour : ok");
  std::vector<std::thread> v; std::atomic<int> bons{0};
  for (int i = 0; i < 8; i++) v.emplace_back([&, i] { if (echo(28443, 60000 + i, i)) bons++; });
  for (auto& x : v) x.join();
  assert(bons == 8); puts("8 en même temps, 3 places pour eux : ok");
  { int s = client(28081); char b; assert(recv(s, &b, 1, 0) <= 0); close(s); } puts("personne au bout : fermé, ok");
  for (int i = 0; i < 50; i++) { int s = client(28443); send(s, "abc", 3, 0); linger l{1, 0}; setsockopt(s, SOL_SOCKET, SO_LINGER, &l, sizeof l); close(s); }   // coupés net
  usleep(300000);
  assert(echo(28443, 1000, 9)); puts("après 50 coupures nettes : ok");
  { int l[5]; for (int& s : l) { s = client(28443); send(s, "a", 1, 0); } usleep(100000);          // Gemini et la caméra prennent tout ce qu'ils peuvent
    uint32_t t0 = ms(); assert(echo(28082, 300, 3) && ms() - t0 < 200); puts("tout est pris : la base (STOP) passe quand même : ok");
    int m = client(28082); usleep(1700000); t0 = ms(); assert(echo(28082, 300, 4) && ms() - t0 < 300); close(m); puts("une liaison muette ne bloque pas la base : ok");
    for (int s : l) close(s); usleep(300000); assert(echo(28443, 1000, 5)); }
  { int fil = client(28082); send(fil, "bonjour", 7, 0); usleep(3300000);                          // le fil du joystick, gardé ouvert, ne prend pas la place du reste
    int l[5]; for (int& s : l) { s = client(28443); send(s, "a", 1, 0); } usleep(100000);
    uint32_t t0 = ms(); assert(echo(28082, 300, 6) && ms() - t0 < 200); char b[8]; assert(recv(fil, b, 7, 0) == 7 && send(fil, "x", 1, 0) == 1 && recv(fil, b, 1, 0) == 1);
    puts("fil du joystick ouvert et tout est pris : /stop et le fil passent : ok"); for (int s : l) close(s); close(fil); usleep(300000); }
  { uint32_t t0 = ms(), pire = 0; for (int i = 0; i < 200; i++) { uint32_t a = ms(); assert(echo(28082, 120, i)); pire = std::max(pire, ms() - a); }
    printf("joystick : 200 ordres en %u ms, le pire %u ms : ok\n", ms() - t0, pire); }
  // comme une carte : elle répond 60 Ko puis ferme ; le visiteur doit tout avoir, puis la fin
  { int h = socket(AF_INET, SOCK_STREAM, 0); setsockopt(h, SOL_SOCKET, SO_REUSEADDR, &oui, sizeof oui); a.sin_port = htons(28099); assert(!bind(h, (sockaddr*)&a, sizeof a) && !listen(h, 8));
    std::thread([h] { for (;;) { int c = accept(h, 0, 0); char b[100]; recv(c, b, 100, 0); std::string r(60000, 'r'); size_t d = 0; while (d < r.size()) { ssize_t m = send(c, r.data() + d, r.size() - d, 0); if (m <= 0) break; d += m; } close(c); } }).detach();
    for (int i = 0; i < 20; i++) { int s = client(28081); send(s, "GET", 3, 0); size_t n = 0; ssize_t k; char b[4000]; while ((k = recv(s, b, sizeof b, 0)) > 0) n += k; assert(n == 60000 && k == 0); close(s); }
    puts("réponse entière, puis fin : ok"); }
  usleep(1500000); fini = true; t.join();
  for (auto& q : e.paires) assert(q.s[0] < 0 && q.s[1] < 0 && !q.t[0] && !q.t[1]);
  relais::fermer(e); puts("tout est rendu : ok");
  fflush(stdout); _exit(0);
}
