// Fait charger, dormir et débrancher la batterie, et vérifie le pourcentage affiché.
#include "../hachure/charge.h"
#include <stdio.h>
static int mal = 0;
static void attend(const char *quoi, int a, int b) { if (a != b) { mal++; printf("  %s : %d au lieu de %d\n", quoi, a, b); } }
int main() {
  Memoire m{7, 7, 7}; attend("mémoire inconnue, câble branché : la jauge", releve(m, 3978, 25, true, true), 25);
  m.range(0, 0); attend("vide puis chargée pendant le sommeil", releve(m, 3978, 25, true, true), 25);
  for (int j = 26; j <= 60; j++) releve(m, 4050, j, true, true); attend("charge suivie pas à pas", m.p, 60);
  m.range(80, 50); attend("la jauge part plus bas que l’affichage", releve(m, 4100, 60, true, true), 90);
  attend("jamais 100 avant la fin", releve(m, 4190, 95, true, true), 99); attend("fin de charge", releve(m, 4180, 100, true, false), 100);
  attend("débranchée, pleine", releve(m, 4150, 100, false, false), 100); attend("en baisse", releve(m, 3900, 100, false, false), 72);
  attend("un frémissement ne la fait pas remonter", releve(m, 3910, 100, false, false), 72); attend("une vraie erreur se corrige", releve(m, 4000, 100, false, false), 88);
  m.range(50, 90); attend("rebranchée, jauge redescendue", releve(m, 3950, 40, true, true), 50); attend("puis elle regagne", releve(m, 3950, 45, true, true), 55);
  attend("jauge muette", releve(m, 3950, -1, true, true), 55);
  printf("batterie : anomalies %d\n", mal); return mal > 0;
}
