// Rend un morceau sur ordinateur : son en .f32 (48 kHz, mono) et images .pgm aux instants demandés.
#include "../hachure/image.h"
#include "../hachure/synthe.h"
#include <chrono>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
static Moteur m; static Synthe s; static Image im;
int main(int n, char **v) {   // numéro vue durée sortie [instants…]
  m.S.vue = atoi(v[2]); double fin = atof(v[3]); std::string d = v[4]; if (getenv("BRUIT")) m.S.bruit = atof(getenv("BRUIT")); if (getenv("DENS")) m.S.dens = atof(getenv("DENS")); if (getenv("BATT")) { im.batt = atoi(getenv("BATT")); im.charge = getenv("CHARGE"); } if (getenv("MOT")) strcpy(im.mot, getenv("MOT"));
  s.demarre(); m.puits = [](const Note &q) { s.joue(q); }; m.charge(strtoul(v[1], 0, 16), .05);
  FILE *f = fopen((d + ".f32").c_str(), "wb"); float b[BLOC]; int k = 5, plein = 0; float crete = 0; double e = 0; long N = 0;
  while (s.maintenant() < fin) {
    double t = s.maintenant(); m.avance(t + (double)BLOC / FE);
    if (k < n && t >= atof(v[k])) { im.m = m; im.prepare(t); FILE *g = fopen((d + "-" + v[k] + ".pgm").c_str(), "wb"); fprintf(g, "P5 410 502 255\n"); uint8_t l[LARGEUR]; for (int y = 0; y < HAUTEUR; y++) { im.ligne(y, l); fwrite(l, 1, LARGEUR, g); } fclose(g); k++; }
    s.bloc(m, b); fwrite(b, 4, BLOC, f); for (float x : b) { if (!(fabsf(x) < 1)) plein++; crete = fmaxf(crete, fabsf(x)); e += x * x; N++; }
    static int maxi = 0; if (s.actives() > maxi) maxi = s.actives(); if (s.maintenant() >= fin) printf("crête %.3f, moyenne %.1f dB, voix max %d sur %d, notes perdues %u, hors limites %d\n", crete, 10 * log10(e / N + 1e-12), maxi, NB_VOIX, s.perdues, plein);
  }
}
