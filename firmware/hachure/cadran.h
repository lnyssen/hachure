// Hachure – la montre, quand l’instrument est arrêté : la date et la batterie en haut, les heures, les minutes.
#pragma once
#include <stdint.h>
struct Cadran { int h = 0, min = 0, batt = -1; bool charge = false, reglee = true; char texte[24] = ""; void date(int jour, int quantieme, int mois); void ligne(int y, uint8_t *l) const; };
