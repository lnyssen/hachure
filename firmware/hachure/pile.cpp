#include "pile.h"
#include "moteur.h"
#include "police.h"
#include <stdio.h>
#include <string.h>

int largeurTexte(const char *t) { int x = 0; for (; *t; t++) x += GLYPHES[(uint8_t)*t - 32].av; return x; }
void ecris(const char *t, int x, int y, uint8_t *l) {
  if (y < 0 || y >= POLICE_H) return; if (x < 0) x = 0;
  for (; *t; t++) { const Glyphe &c = GLYPHES[(uint8_t)*t - 32]; if (x + c.dx + c.l > LARGEUR) break; for (int i = 0; i < c.l; i++) l[x + c.dx + i] |= ENCRE[c.o + y * c.l + i]; x += c.av; }
}

static const int HAUT = 22, H = 19, E = 9, G = 4, DROITE = LARGEUR - 46;   // la dalle est arrondie : ni trop haut, ni trop à droite
void pile(int y, uint8_t *l, int pourcent, bool charge) {
  int j = y - HAUT; if (pourcent < 0 || j < -8 || j >= H + 8) return; if (pourcent > 100) pourcent = 100;
  char t[8]; snprintf(t, sizeof t, "%d%%", pourcent);
  int xt = DROITE - largeurTexte(t), x = xt - 10 - 5 * E - 4 * G, xe = x - 8 - 12, x0 = (charge ? xe : x) - 10; memset(l + x0, 0, DROITE + 10 - x0);
  ecris(t, xt, j + 3, l); if (j < 0 || j >= H) return;
  int n = (pourcent + 19) / 20; for (int i = 0; i < 5; i++) if (i < n || j >= H - 3) memset(l + x + i * (E + G), 255, E);   // barre vide : son pied
  if (!charge) return;
  float v = (j + .5f) / H, w = 12, a, b;                                 // l’éclair, en deux morceaux décalés
  if (v < .56f) { a = .5f * (1 - v / .56f) * w; b = v > .44f ? w : a + .42f * w; } else { float s = (v - .56f) / .44f; a = (.46f - .26f * s) * w; b = (1 - .8f * s) * w + 1; }
  int p = xe + (int)(a + .5f), q = xe + (int)(b + .5f); if (q > p) memset(l + p, 255, q - p);
}
