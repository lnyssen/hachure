// Secoue l’instrument au hasard (doigts, boutons, inclinaison, nouveaux morceaux) avec les détecteurs d’erreurs mémoire.
#include "../hachure/image.h"
#include "../hachure/synthe.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static Moteur m; static Synthe s; static Image im;
int main() {
  s.demarre(); m.puits = [](const Note &q) { s.joue(q); }; m.charge(1, .1); Alea r{7}; Doigt d[2]; bool la[2] = {}; float b[BLOC], crete = 0; uint8_t l[LARGEUR + 2]; int mal = 0;
  for (int k = 0; k < 60000; k++) {
    double t = s.maintenant(); double h = r();
    if (h < .1) { int i = r.de(2); if (!la[i]) { la[i] = true; m.doigts++; } m.pose(d[i], r.de(LARGEUR), r.de(HAUTEUR), t, im.mot, sizeof im.mot); }
    else if (h < .13) { int i = r.de(2); if (la[i]) { la[i] = false; m.doigts--; m.leve(d[i]); } }
    else if (h < .14) { m.S.vue = r.de(NB_VUES); for (int i = 0; i < 2; i++) if (la[i]) { la[i] = false; m.doigts--; m.leve(d[i]); } }
    else if (h < .142) m.suivant(t); else if (h < .15) m.S.begaie = !m.S.begaie; else if (h < .155) m.S.fige = !m.S.fige;
    else if (h < .2) { m.S.tx = r() * 2 - 1; m.S.ty = r() * 2 - 1; } else if (h < .205) { m.S.dens = r(); m.S.vol = r(); m.S.bruit = r(); }
    m.avance(t + (double)BLOC / FE); s.bloc(m, b); for (float x : b) { if (!(fabsf(x) < .96f)) mal++; crete = fmaxf(crete, fabsf(x)); }
    if (k % 40 == 0) { im.m = m; im.prepare(t); for (int y = 0; y < HAUTEUR; y++) { l[LARGEUR] = 77; im.ligne(y, l); if (l[LARGEUR] != 77) mal++; } }
  }
  printf("%.0f s jouées, crête %.2f, notes perdues %u, anomalies %d\n", s.maintenant(), crete, s.perdues, mal); return mal || s.perdues;
}
