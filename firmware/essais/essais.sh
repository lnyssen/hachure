#!/bin/sh
# Vérifie sur ordinateur que la carte joue les mêmes notes que la page, puis secoue l’instrument. Demande g++, node et python3.
set -e; cd "$(dirname "$0")"; T=$(mktemp -d)
g++ -std=c++17 -O1 parite.cpp ../hachure/moteur.cpp -o $T/parite
for n in "3A7F0 0 0.15" "00000 0 1" "FFFFF 0 0.5" "77B6D 1 0.15" "BEEF1 2 0.8" "12345 3 0.15" "ACF1F 0 0.15"; do
  $T/parite $n > $T/carte; node parite.mjs $n > $T/page; printf '%s : ' "$n"; python3 compare.py $T/carte $T/page; done
g++ -std=c++17 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all secoue.cpp ../hachure/moteur.cpp ../hachure/synthe.cpp ../hachure/image.cpp ../hachure/pile.cpp -o $T/secoue; $T/secoue
g++ -std=c++17 -O1 reprise.cpp ../hachure/moteur.cpp ../hachure/synthe.cpp -o $T/reprise; $T/reprise
