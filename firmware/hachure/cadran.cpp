#include "cadran.h"
#include "chiffres.h"
#include "moteur.h"
#include "police.h"
#include <stdio.h>
#include <string.h>

void Cadran::date(int jour, int quantieme, int mois) {   // é = \x7f et û = \x80 dans police.h
  static const char *J[] = {"dimanche", "lundi", "mardi", "mercredi", "jeudi", "vendredi", "samedi"};
  static const char *M[] = {"janvier", "f\x7fvrier", "mars", "avril", "mai", "juin", "juillet", "ao\x80t", "septembre", "octobre", "novembre", "d\x7f" "cembre"};
  snprintf(texte, sizeof texte, "%s %d%s %s", J[jour % 7], quantieme, quantieme == 1 ? "er" : "", M[mois % 12]);
}
static void nombre(int n, int y, uint8_t *l) {            // deux chiffres centrés
  if (y < 0 || y >= CHIFFRE_H) return; const Chiffre &a = CHIFFRES[n / 10 % 10], &b = CHIFFRES[n % 10]; int x = (LARGEUR - a.l - b.l - 12) / 2;
  memcpy(l + x, ENCRE_CHIFFRES + a.o + y * a.l, a.l); memcpy(l + x + a.l + 12, ENCRE_CHIFFRES + b.o + y * b.l, b.l);
}
void Cadran::ligne(int y, uint8_t *l) const {
  memset(l, 0, LARGEUR); nombre(h, y - 24, l); nombre(min, y - (HAUTEUR - 24 - CHIFFRE_H), l);
  if (y >= 216 && y < 246) for (int i = 0; i < 60; i++) { int x = 26 + i * 6, e = i < min ? 4 : 1; if (i < min || (y >= 229 && y < 233)) memset(l + x, 255, e); }
  int yy = y - 259; if (yy < 0 || yy >= POLICE_H) return;
  int x = 0; for (const char *p = texte; *p; p++) x += GLYPHES[(uint8_t)*p - 32].av; x = (LARGEUR - x) / 2; if (x < 0) x = 0;
  for (const char *p = texte; *p; p++) { const Glyphe &c = GLYPHES[(uint8_t)*p - 32]; if (x + c.dx + c.l > LARGEUR) break; for (int i = 0; i < c.l; i++) l[x + c.dx + i] |= ENCRE[c.o + yy * c.l + i]; x += c.av; }
}
