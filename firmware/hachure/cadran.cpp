#include "cadran.h"
#include "chiffres.h"
#include "moteur.h"
#include "pile.h"
#include <string.h>

static void nombre(int n, int y, uint8_t *l) {            // deux chiffres centrés
  if (y < 0 || y >= CHIFFRE_H) return; const Chiffre &a = CHIFFRES[n / 10 % 10], &b = CHIFFRES[n % 10]; int x = (LARGEUR - a.l - b.l - 12) / 2;
  memcpy(l + x, ENCRE_CHIFFRES + a.o + y * a.l, a.l); memcpy(l + x + a.l + 12, ENCRE_CHIFFRES + b.o + y * b.l, b.l);
}
void Cadran::ligne(int y, uint8_t *l) const {
  memset(l, 0, LARGEUR); pile(y, l, batt, charge);
  if (!reglee) { static const char *T = "heure non r\x7fgl\x7f" "e"; ecris(T, (LARGEUR - largeurTexte(T)) / 2, y - 238, l); return; }
  nombre(h, y - 72, l); nombre(min, y - 286, l);
}
