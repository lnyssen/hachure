// Avec un quatrième argument, des doigts, l’inclinaison et le bégaiement s’en mêlent (Phase).
// Écrit toutes les notes d’un morceau, une par ligne, pour les comparer à celles de la page.
#include "../hachure/moteur.h"
#include <stdio.h>
#include <stdlib.h>
int main(int k, char **v) {
  static Moteur m; m.S.vue = atoi(v[2]); m.S.bruit = atof(v[3]); if (getenv("TEMPO")) m.S.tempo = atof(getenv("TEMPO")); m.puits = [](const Note &n) { printf("%d %.6f %.4f %.6f %.5f %d\n", n.type, n.t, n.f, n.d, n.a, n.bits); };
  m.charge(strtoul(v[1], 0, 16), 0); static Doigt d, e; char x[40];
  while (m.forme.n < PAS_MORCEAU) {
    int q = k > 4 ? m.forme.n % 160 : -1; if (q == 40) m.pose(d, 350, 100, m.pr, x, 40); if (q == 60) m.pose(e, 30, 450, m.pr, x, 40); if (q == 70) m.leve(e); if (q == 75) m.leve(d);
    if (q == 100) m.S.tx = .5; if (q == 120) m.S.tx = 0; if (q == 140) m.S.begaie = true; if (q == 150) m.S.begaie = false; m.avance(m.pr + 1e-9);
  }
}
