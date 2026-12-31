// Hachure – le pourcentage de batterie. Sans appel à la carte : essais/charge.cpp le vérifie sur ordinateur.
// Sur batterie, il vient de la tension, comme pour la montre Lo-Res : la jauge de l’AXP2101 se trompe hors charge.
// En charge, la tension ment à son tour : dernier chiffre connu, plus ce que la jauge a gagné, sommeil compris.
#pragma once
#include <stdint.h>

struct Memoire {                                          // survit au sommeil : dernier chiffre, et la jauge au même moment
  int32_t p, jauge, verif;
  void range(int p_, int j) { p = p_; jauge = j; verif = ~(p * 1000 + j); }
  bool ok() const { return p >= 0 && p <= 100 && jauge >= 0 && jauge <= 100 && verif == ~(p * 1000 + jauge); }
};
inline int pourcent(int mv) {
  static const int16_t T[][2] = {{4150, 100}, {4080, 95}, {4000, 88}, {3950, 80}, {3900, 72}, {3850, 63}, {3800, 53}, {3760, 43}, {3730, 35}, {3700, 27}, {3680, 20}, {3650, 14}, {3600, 8}, {3500, 3}, {3400, 0}};
  if (mv >= T[0][0]) return 100;
  for (int i = 1; i < 15; i++) if (mv >= T[i][0]) return T[i][1] + (T[i - 1][1] - T[i][1]) * (mv - T[i][0]) / (T[i - 1][0] - T[i][0]);
  return 0;
}
// Un relevé : mv déjà corrigée de la chute, jauge de 0 à 100 ou -1 si elle ne répond pas.
inline int releve(Memoire &m, int mv, int jauge, bool cable, bool enCharge) {
  const bool su = m.ok(); const int j = jauge >= 0 && jauge <= 100 ? jauge : su ? m.jauge : 0; int p;
  if (!cable) { p = pourcent(mv); if (su && p > m.p && p < m.p + 10) p = m.p; }          // sans chargeur, elle ne remonte pas pour un frémissement
  else {
    p = su ? m.p + (j > m.jauge ? j - m.jauge : 0) : j;
    if (enCharge) { if (p > 99) p = 99; } else if (p >= 99 || mv >= 4100) p = 100;
  }
  m.range(p, j); return p;
}
