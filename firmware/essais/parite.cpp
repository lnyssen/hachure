// Écrit toutes les notes d’un morceau, une par ligne, pour les comparer à celles de la page.
#include "../hachure/moteur.h"
#include <stdio.h>
#include <stdlib.h>
int main(int, char **v) {
  static Moteur m; m.S.vue = atoi(v[2]); m.S.bruit = atof(v[3]); m.puits = [](const Note &n) { printf("%d %.6f %.4f %.6f %.5f %d\n", n.type, n.t, n.f, n.d, n.a, n.bits); };
  m.charge(strtoul(v[1], 0, 16), 0); while (m.forme.n < PAS_MORCEAU) m.avance(m.pr + 1e-9);
}
