#!/bin/sh
# Vérifie sur ordinateur que la carte joue les mêmes notes que la page, puis secoue l’instrument. Demande g++, node et python3.
set -e; cd "$(dirname "$0")"; T=$(mktemp -d)
g++ -std=c++17 -O1 parite.cpp ../hachure/moteur.cpp -o $T/parite
for n in "3A7F0 0 0.15" "00000 0 1" "FFFFF 0 0.5" "77B6D 1 0.15" "BEEF1 2 0.8" "12345 3 0.15" "ACF1F 0 0.15" "3A7F0 4 0.15" "00000 4 0.15" "BEEF1 4 0.15" "77B6D 4 0.15 doigts" "12345 4 0.15 doigts" "FFFFF 4 0.15 doigts"; do
  $T/parite $n > $T/carte; node parite.mjs $n > $T/page; printf '%s : ' "$n"; python3 compare.py $T/carte $T/page; done
for b in 60 97 160; do for v in 0 4; do
  export TEMPO=$b; $T/parite 3A7F0 $v 0.15 > $T/carte; node parite.mjs 3A7F0 $v 0.15 > $T/page; printf 'tempo %s, écran %s : ' $b $v; python3 compare.py $T/carte $T/page; done; done; unset TEMPO
g++ -std=c++17 -O1 charge.cpp -o $T/charge; $T/charge
g++ -std=c++17 -O1 battue.cpp ../hachure/moteur.cpp -o $T/battue; $T/battue
g++ -std=c++17 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all secoue.cpp ../hachure/moteur.cpp ../hachure/synthe.cpp ../hachure/image.cpp ../hachure/pile.cpp -o $T/secoue; $T/secoue
g++ -std=c++17 -O1 reprise.cpp ../hachure/moteur.cpp ../hachure/synthe.cpp -o $T/reprise; $T/reprise
