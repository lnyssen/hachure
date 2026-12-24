// Hachure – la montre, quand l’instrument est arrêté : heures, soixante traits pour les minutes, date, minutes.
#pragma once
#include <stdint.h>
struct Cadran { int h = 0, min = 0; char texte[40] = ""; void date(int jour, int quantieme, int mois); void ligne(int y, uint8_t *l) const; };
