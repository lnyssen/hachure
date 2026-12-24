// Hachure – la batterie, en haut à droite de tous les écrans : cinq barres, une par 20 %, le chiffre, et un éclair sur secteur.
#pragma once
#include <stdint.h>
int largeurTexte(const char *t);
void ecris(const char *t, int x, int y, uint8_t *l);                     // y : ligne dans le texte
void pile(int y, uint8_t *l, int pourcent, bool charge);                 // sur un fond noir, rien si pourcent < 0
