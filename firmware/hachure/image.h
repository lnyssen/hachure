// Hachure – l’image, calculée ligne par ligne depuis l’état du moteur, sans mémoire d’écran.
// Chaque pixel vaut de 0 (noir) à 255 (blanc) ; les valeurs entre les deux n’existent que sur les bords des traits.
#pragma once
#include "moteur.h"

struct Image {
  Moteur m; int batt = -1; bool charge = false;    // batterie en %, -1 si inconnue
  char mot[32] = "";                   // copie de l’état, prise sous verrou ; mot affiché en haut, vide sinon
  void prepare(double t);                        // une fois par image
  void ligne(int y, uint8_t *l);                 // LARGEUR octets
private:
  struct Grille { float P, d, a, cx, cy; uint8_t cov[1024]; } g[2];
  float glisse = 0, bph[4], bP[4], bE[4]; double avant = -1; int motL = 0;
  uint8_t rang[3][LARGEUR];                      // Phase : peigne du haut, écart, peigne du bas
  void phase(double t);
  void code(int y, uint8_t *l, float ox, float sx, float oy, float sy, int c0, int c1, bool passe);
  void trame(int y, uint8_t *l, float ox, float oy, int c0, int c1);
  void signal(int y, uint8_t *l, float ox, float sx, float oy, int c0, int c1);
};
