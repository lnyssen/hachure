// Hachure – la montre, quand l’instrument est arrêté : heures, minutes, et la batterie en haut à droite.
#pragma once
#include <stdint.h>
struct Cadran { int h = 0, min = 0, batt = -1; bool charge = false, reglee = true; void ligne(int y, uint8_t *l) const; };
