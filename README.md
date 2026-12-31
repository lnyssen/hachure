# Hachure

Instrument génératif en noir et blanc : l’image est calculée depuis le son. Né le 24/12/2026, projet à part de la montre Lo-Res.

**Le nom.** Des traits parallèles qui font une valeur de gris, et un son haché.

## Règles du jeu
- Trois couches : **Code** (16 pas, 5 voix, automate cellulaire 30, 90, 110 ou 150), **Trame** (moiré = battement de deux sinus), **Signal** (période des rayures = 10 560 / fréquence, polyrythme 16/12/10/7).
- Un écran à part, **Phase** : deux peignes identiques, l’un dérive puis se recale d’un pas ; au milieu, le ou exclusif des deux. Un tour complet ramène l’unisson et un nouveau motif, un sur deux au moins une octave plus bas. Une basse longue marque chaque recalage. Il ne joue pas dans Ensemble : les morceaux numérotés ne changent pas.
- Un **numéro** de cinq caractères (00000 à FFFFF) fixe tout. À réglages égaux et sans intervention, il rejoue le même morceau : 12 parties de 8 mesures, 3 min 12 à 120.
- Sinus, bruit, clics, impulsion, donnée binaire lue à voix haute (1 = 1 200 Hz, 0 = 2 200 Hz). Rien d’échantillonné, pas de réverbération.
- Noir, blanc, aucun dégradé, aucun gris.

## Fichiers
| Fichier | Rôle |
|---|---|
| `web/etat.js` | état partagé, hasard rejouable |
| `web/son.js` | synthèse, enregistrement |
| `web/couches.js` | les trois couches, Phase, la forme, l’écran Ensemble |
| `web/affiche.js` | affiche SVG 500 × 700 mm, 64 mesures |
| `web/app.js` | horloge, doigts, capteurs, commandes |

L’ordre des tirages au hasard compte : toute modification de `web/couches.js` se reporte dans `firmware/hachure/moteur.cpp`.

Essai local : `python3 -m http.server` dans `web/`, puis http://localhost:8000. Affiche et enregistrement du son : seulement dans l’artefact claude.ai.

## Carte
Cible : Waveshare ESP32-S3-Touch-AMOLED-2.06, 410 × 502. Programme dans `firmware/hachure/`, installé sur la carte depuis le 24/12/2026.

**À l’arrêt, une montre.** Date et batterie en haut, heures et minutes dessous. Son, tactile, inclinaison et micros sont éteints ; après 8 secondes l’écran aussi, et le processeur passe en sommeil profond. Bouton du bas : l’heure. Bouton du haut : l’instrument reprend le morceau au même endroit.

**La ligne du haut**, la même partout : à gauche la date (montre) ou le nom affiché un instant (instrument), à droite la batterie. Une barre par 20 %, et un éclair quand le câble est branché. Le pourcentage est estimé depuis la tension, parce que la jauge de la puce d’alimentation se trompe sur cette batterie.

**Régler l’heure** : envoyer `T` suivi des secondes depuis 1970 sur le port série (115200), par exemple `T1798119000`. `?` donne l’heure. L’horloge de la carte la garde.

| Geste | Effet |
|---|---|
| Un ou deux doigts | jouer, comme sur la page |
| Bouton du haut, bref | nouveau morceau |
| Bouton du haut, long (0,6 s) | écran suivant |
| Bouton du haut tenu, doigt glissé | volume (vertical), densité (horizontal) |
| Bouton du haut tenu, doigt tapé en rythme | tempo, de 60 à 160 (deux coups au moins) |
| Bouton du bas, bref | arrêter : la carte devient une montre |
| Les deux boutons | figer ou reprendre |
| Bouton du bas, tenu | bégayer (à 6 s, la carte s’éteint : c’est le matériel) |
| Incliner | comme la croix de la page ; le zéro se recale en une vingtaine de secondes |

| Fichier | Rôle |
|---|---|
| `moteur` | partition, trois couches et Phase, portage de `web/couches.js` |
| `synthe` | son à 48 kHz, 96 voix, portage de `web/son.js` |
| `image` | image calculée ligne par ligne, sans mémoire d’écran |
| `cadran` | la montre |
| `pile` | la ligne du haut : date ou nom, batterie |
| `carte.cpp`, `broches.h` | écran, tactile, boutons, inclinaison, haut-parleur |
| `es8311*` | pilote du codec (Espressif, licence Apache 2.0) |

**Vérifier sans la carte** : `firmware/essais/essais.sh` compare les notes de la carte et de la page sur 7 morceaux, puis secoue l’instrument au hasard et vérifie la reprise après un arrêt.

**Compiler** : cœur Arduino esp32 3.3.11, bibliothèques GFX Library for Arduino 1.6.9, SensorLib 0.3.1, XPowersLib 0.3.0.
`arduino-cli compile -b esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=32M,PSRAM=opi,PartitionScheme=app5M_fat24M_32MB firmware/hachure`

**À vérifier au premier essai** : rendu des graves, délai entre le doigt et le son, images par seconde (le port série écrit les mesures toutes les 5 secondes), second doigt, sens de l’inclinaison (`INCLINE_X`, `INCLINE_Y`).

**Pas fait** : le micro de la carte. Le réglage « bruit de la pièce » y reste à 15 %.

## Licence
Code sous licence MIT (`LICENSE`). Deux éléments gardent la leur :
- le pilote `firmware/hachure/es8311*`, d’Espressif : Apache 2.0 (`firmware/hachure/LICENSE-es8311.txt`) ;
- la police Inter Tight, dans `firmware/polices/` et `firmware/hachure/police.h` : SIL Open Font License (`firmware/polices/OFL-InterTight.txt`).
