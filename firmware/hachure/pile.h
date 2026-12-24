// Hachure – la ligne du haut, la même sur tous les écrans : à gauche la date ou le nom, à droite la batterie.
// Batterie : cinq barres, une par 20 %, le chiffre, et un éclair sur secteur.
#pragma once
#include <stdint.h>
int largeurTexte(const char *t);
void ecris(const char *t, int x, int y, uint8_t *l);                                   // y : ligne dans le texte
void entete(int y, uint8_t *l, const char *gauche, int pourcent, bool charge);         // sur fond noir ; batterie absente si pourcent < 0
