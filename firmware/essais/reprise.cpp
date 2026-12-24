// Arrête l’instrument au milieu d’un morceau, le reprend comme après un sommeil, et compare à une lecture sans arrêt.
#include "../hachure/synthe.h"
#include <stdio.h>
#include <string.h>
#include <vector>
static std::vector<Note> L;
static void joue(Moteur &m, Synthe &s, double fin) { float b[BLOC]; while (s.maintenant() < fin) { m.avance(s.maintenant() + (double)BLOC / FE); s.bloc(m, b); } }
int main() {
  auto puits = [](const Note &n) { L.push_back(n); }; static Moteur m, r; static Synthe s, q; static uint8_t garde[sizeof(Moteur)];
  s.demarre(); m.puits = puits; m.charge(0x3A7F0, .15); joue(m, s, 40); double h = s.maintenant(); memcpy(garde, (void *)&m, sizeof m); size_t n = L.size(); joue(m, s, 70);
  std::vector<Note> a(L.begin() + n, L.end()); L.clear(); memcpy((void *)&r, garde, sizeof r); r.puits = puits; q.demarre(); q.reprend(h); joue(r, q, 70);
  int d = a.size() != L.size(); for (size_t i = 0; i < a.size() && i < L.size(); i++) d += a[i].t != L[i].t || a[i].f != L[i].f || a[i].type != L[i].type;
  printf("reprise : %zu notes, %d différentes\n", L.size(), d); return d;
}
