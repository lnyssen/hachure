// Hachure – la synthèse : sinus, bruit, impulsion, donnée. Mêmes enveloppes et même chaîne de sortie que web/son.js.
#pragma once
#include "moteur.h"

constexpr int FE = 48000, BLOC = 128, NB_VOIX = 96;

struct Biquad { float b0, b1, b2, a1, a2, z1 = 0, z2 = 0; void passeHaut(float f); float operator()(float x) { float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };

struct Synthe {
  void demarre();
  void joue(const Note &n);                      // une note, à son heure (jamais dans le passé)
  void bloc(const Moteur &m, float *s);          // calcule BLOC échantillons, entre -1 et 1
  void reprend(double t) { n = (uint64_t)(t * FE + .5); }   // remet l’horloge où elle s’était arrêtée
  double maintenant() const { return (double)n / FE; }
  int actives() const { int k = 0; for (auto &v : voix) k += v.libre ? 0 : 1; return k; }
  uint32_t perdues = 0;                          // notes refusées, toutes les voix étant prises
private:
  struct Voix { bool libre = true; TypeNote type; uint16_t bits; int attente, i, fin, tient; float a, env, pente, f, k; uint32_t ph, inc; Biquad q; } voix[NB_VOIX];
  struct Tenu { uint32_t ph = 0; float f = 110, g = 0; } tenus[6];
  uint64_t n = 0; uint32_t graine = 0x9E3779B9; float ecarte = 1, volume = 0, env = 0, gain = 1, kn = 5, seuil, appoint; Biquad net;
  float courbe(float x) const;
};
