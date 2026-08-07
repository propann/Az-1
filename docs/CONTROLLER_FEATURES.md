# Fonctions logicielles du contrôleur Az-1

Ce document décrit les fonctions développées dans le firmware du Teensy
contrôleur. Elles compilent, mais restent à valider sur la machine physique.

## Navigation des deux OLED

L'écran OLED gauche affiche les menus des encodeurs 1 et 2. L'écran droit affiche
ceux des encodeurs 3 et 4.

Pour chaque encodeur :

- en mode direct, la rotation pilote son paramètre principal ;
- appui court : sortir du mode direct, entrer dans un élément ou valider ;
- rotation hors édition : parcourir les éléments du menu ;
- rotation en édition : modifier la valeur affichée ;
- appui long : revenir au paramètre principal ;
- appui long sur l'encodeur 4 déjà revenu au volume : quitter le mode DAW.

Le symbole `*` indique une valeur en cours d'édition. Le symbole `>` indique la
navigation dans la liste.

## Encodeur 1 — Performance

| Élément | Fonction |
| --- | --- |
| CUTOFF | Cutoff relatif du Dexed sélectionné |
| MODE | NORMAL, SPLIT ou LAYER |
| OCTAVE | Transposition globale de -4 à +4 octaves |
| VELOCITY | Vélocité fixe de 1 à 127 |
| SPLIT | Point de séparation de C1 à C7 |
| PANIC | Notes Off, sustain coupé, pitch centré et séquenceur arrêté |

En mode SPLIT, la zone basse joue sur le canal 1 et la zone haute sur le canal 2.
En mode LAYER, chaque note est envoyée simultanément sur les canaux 1 et 2.

## Encodeur 2 — Son

| Élément | Fonction |
| --- | --- |
| RESONANCE | Résonance relative du Dexed sélectionné |
| SCALE | OFF, MAJOR, MINOR ou PENTA |
| ROOT | Fondamentale de la gamme, de C à B |
| CHORD | OFF, MAJOR, MINOR ou 7TH |
| SUSTAIN | Verrouillage logiciel du sustain |

La correction de gamme rabat une note hors gamme vers la note autorisée
immédiatement inférieure. Le mode accord génère une triade ou un accord de
septième et mémorise toutes les notes produites pour garantir leur libération.

## Encodeur 3 — Séquenceur

| Élément | Fonction |
| --- | --- |
| REVERB | Envoi relatif vers la réverbération |
| ARP | OFF, UP, DOWN ou RANDOM |
| RATE | 500, 250, 125 ou 63 ms par pas |
| GATE | Durée de note de 10 à 100 % du pas |
| PLAY | Démarrage du séquenceur maître |
| STOP | Arrêt du séquenceur maître |
| RECORD | Activation de l'enregistrement maître |

L'arpégiateur fonctionne localement et respecte le split, le layer, la gamme et
les accords. Toute modification de routage libère les notes avant d'appliquer le
nouveau réglage.

## Encodeur 4 — Système

| Élément | Fonction |
| --- | --- |
| VOLUME | Volume relatif du Dexed sélectionné |
| PROFILE | Sélection d'un des quatre profils EEPROM |
| AUTO START | Démarrage direct en mode DAW |
| JOY DEAD | Zone morte du joystick, de 4 à 64 |
| SAVE | Sauvegarde du profil courant |
| EXIT | Retour au menu principal avec All Notes Off |

Le bouton physique SAVE enregistre également le profil courant. UNDO recharge la
dernière version sauvegardée du profil.

## Raccourcis vers le maître

Les boutons suivants ouvrent directement une page du maître :

| Bouton | Page maître |
| --- | --- |
| TEMPO | Réglages du séquenceur |
| SAVE | Sauvegarde de performance |
| SETTINGS | Réglages système |
| TRACKS | Éditeur de pattern |
| MIXER | Mixeur |
| PLUGINS | Sélection de voix/instrument |
| MODIFIERS | Contrôleurs Dexed |
| SEQUENCERS | Live Sequencer |
| LOOP / LOOP IN / LOOP OUT | Live Sequencer |
| CUT / PASTE / SLICE | Éditeur de pattern |

Ces raccourcis changent la page affichée. Les opérations contextuelles de coupe,
collage, slice et points de boucle devront être vérifiées sur la machine avant de
leur attribuer une mutation directe des données.

## Sécurités

- CONTROL + STOP déclenche Panic ;
- un changement de split, layer, octave, gamme, accord, arpégiateur ou profil
  commence par libérer les notes actives ;
- chaque touche mémorise jusqu'à huit voix générées avec leur canal MIDI ;
- les profils EEPROM utilisent une signature, une version et une somme de
  contrôle ;
- une donnée EEPROM invalide recharge des valeurs sûres par défaut.
