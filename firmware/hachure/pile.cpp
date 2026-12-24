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

static const int HAUT = 44, H = 19, E = 7, G = 3, BORD = 50, BLANC = 12;   // la dalle est arrondie : 44 pixels du haut, 50 des côtés
void entete(int y, uint8_t *l, const char *gauche, int pourcent, bool charge) {
  int j = y - HAUT; if (j < -BLANC || j >= H + BLANC) return; bool nom = gauche && *gauche; const int fin = LARGEUR - BORD;
  int x = fin, xt = fin; char t[8] = ""; bool traits = true;
  if (pourcent >= 0) {
    if (pourcent > 100) pourcent = 100; snprintf(t, sizeof t, "%d%%", pourcent); xt = fin - largeurTexte(t); x = xt - 9 - 5 * E - 4 * G; if (charge) x -= 8 + 12;
    if (nom && BORD + largeurTexte(gauche) + 16 > x) { traits = false; x = xt; }       // nom trop long : les barres s’effacent, le chiffre reste
  }
  if (nom) memset(l + BORD - BLANC, 0, (pourcent < 0 ? largeurTexte(gauche) + 2 * BLANC : LARGEUR - 2 * (BORD - BLANC))); else if (pourcent >= 0) memset(l + x - BLANC, 0, fin + 2 * BLANC - x);
  if (nom) ecris(gauche, BORD, j + 3, l);
  if (pourcent < 0) return;
  ecris(t, xt, j + 3, l); if (!traits || j < 0 || j >= H) return;
  int n = (pourcent + 19) / 20, xb = xt - 9 - 5 * E - 4 * G; for (int i = 0; i < 5; i++) if (i < n || j >= H - 3) memset(l + xb + i * (E + G), 255, E);   // barre vide : son pied
  if (!charge) return;
  float v = (j + .5f) / H, w = 12, a, b;                                 // l’éclair, en deux morceaux décalés
  if (v < .56f) { a = .5f * (1 - v / .56f) * w; b = v > .44f ? w : a + .42f * w; } else { float s = (v - .56f) / .44f; a = (.46f - .26f * s) * w; b = (1 - .8f * s) * w + 1; }
  int p = x + (int)(a + .5f), q = x + (int)(b + .5f); if (q > p) memset(l + p, 255, q - p);
}
