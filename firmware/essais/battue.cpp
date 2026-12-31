// Bat le tempo comme un doigt, avec 15 ms d’imprécision, et vérifie ce que la carte en déduit.
#include "../hachure/moteur.h"
#include <math.h>
#include <stdio.h>
int main() {
  Alea r{5}; int mal = 0; double pire = 0;
  for (int b = 60; b <= 160; b += 5) for (int e = 0; e < 50; e++) {
    Battue q; double v = 0, t = 1000; for (int k = 0; k < 5; k++, t += 60000. / b) { v = q.coup((uint32_t)(t + (r() - .5) * 30)); if (!k && v) mal++; }
    pire = fmax(pire, fabs(v - b) / b); if (v < 60 || v > 160) mal++;
    if (q.coup((uint32_t)(t + 5000))) mal++;     // après une pause, un seul coup ne change rien
  }
  if (pire > .03) mal++; printf("tempo battu : écart de %.1f %% au pire, anomalies %d\n", pire * 100, mal); return mal > 0;
}
