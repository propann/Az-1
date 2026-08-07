# Az-1

Az-1 est une station musicale autonome construite autour de
deux cartes Teensy 4.1. Chaque carte possède un rôle et un firmware distincts :

- le **Teensy maître** exécute MicroDexed-touch, produit le son et gère l'écran
  tactile, les synthétiseurs, les effets et les séquenceurs ;
- le **Teensy contrôleur** lit le clavier et les commandes physiques, pilote les
  deux écrans OLED et transmet les événements MIDI au maître.

La version présente dans ce dépôt est la référence logicielle du matériel Az-1
installé. Le câblage et la matrice de boutons sont figés : les adaptations doivent
être réalisées dans le logiciel sans reprendre le câblage officiel d'un autre
projet.

## État du projet

Les deux firmwares compilent correctement avec PlatformIO. Le protocole MIDI
interne, la gestion des encodeurs, les protections du clavier et la documentation
ont été harmonisés.

- [État d'avancement et essais restant à faire](docs/STATUS.md)
- [Journal des changements](CHANGELOG.md)
- [Index de la documentation](docs/README.md)
- [Architecture détaillée](docs/ARCHITECTURE.md)
- [Critères de qualité du contrôleur](docs/CONTROLLER_QUALITY.md)
- [Fonctions et menus du contrôleur](docs/CONTROLLER_FEATURES.md)
- [Registre des idées mises en attente](docs/IDEES.md)
- [Documentation du clavier](firmware_slave/docs/KEYBOARD.md)
- [Câblage matériel du contrôleur](firmware_slave/docs/README_HARDWARE.md)

La validation finale doit être effectuée avec les deux Teensy flashés et reliés
au matériel réel.

## Architecture

```text
Clavier, boutons, encodeurs, joystick et modulation
                         |
                         v
              +---------------------+
              | Teensy contrôleur   |
              | firmware_slave/     |
              +----------+----------+
                         |
                         | MIDI brut sur Serial1
                         | 2 000 000 bauds
                         v
              +---------------------+
              | Teensy maître       |
              | MicroDexed-touch/   |
              +----------+----------+
                         |
                         v
                    Sortie audio
```

Le contrôleur ne génère aucun son. Le maître est l'instrument et le moteur audio.

## Matériel pris en charge

### Maître

- Teensy 4.1 ;
- configuration PSRAM et écran tactile capacitif ;
- moteur audio MicroDexed-touch ;
- périphériques audio et écran définis par la configuration `az1_master`.

### Contrôleur

- Teensy 4.1 ;
- matrice fixe de 5 lignes par 14 colonnes ;
- une diode individuelle par touche ;
- quatre encodeurs rotatifs EC11 avec boutons ;
- joystick de pitch ;
- potentiomètre de modulation ;
- deux écrans OLED SSD1306 sur le bus I2C.

Les affectations exactes des broches sont documentées dans
[`firmware_slave/docs/KEYBOARD.md`](firmware_slave/docs/KEYBOARD.md). Elles ne
doivent pas être modifiées sans une révision matérielle correspondante.

## Protocole MIDI interne

La liaison entre les deux Teensy utilise `Serial1` à **2 000 000 bauds**. Elle
transporte uniquement des octets MIDI bruts ; les messages de diagnostic restent
sur le port série USB à 115 200 bauds.

| Commande | Message | Canal |
| --- | --- | --- |
| Touches musicales | Note On / Note Off | 1 |
| Joystick | Pitch Bend | 1 |
| Potentiomètre de modulation | CC 1 | 1 |
| Encodeurs | CC relatif `0x01` / `0x41` | 16 privé |
| Boutons et transport | CC 0 / 127 | 16 privé |

Le canal 16 est réservé au panneau Az-1. Le maître intercepte ces messages avant
le routage vers les moteurs de synthèse, ce qui évite de modifier accidentellement
le second moteur Dexed.

Le contrôleur transmet également :

- un message MIDI Active Sensing toutes les 300 ms ;
- la position du joystick et de la modulation toutes les secondes.

Cette resynchronisation permet de démarrer ou redémarrer les deux cartes dans
n'importe quel ordre.

## Commandes actuellement prises en charge

| Commande physique | Fonction côté maître |
| --- | --- |
| Encodeur 1 | Cutoff du Dexed sélectionné |
| CONTROL + encodeur 1 | Changement d'octave, de -4 à +4 |
| Encodeur 2 | Résonance du Dexed sélectionné |
| Encodeur 3 | Envoi vers la réverbération |
| Encodeur 4 | Volume du Dexed sélectionné |
| PLAY | Démarrage du séquenceur |
| STOP | Arrêt du séquenceur |
| RECORD | Activation ou désactivation de l'enregistrement |

Chaque encodeur possède également sa propre branche d'affichage sur les OLED.

## Compilation

### Prérequis

- Visual Studio Code avec l'extension PlatformIO, ou PlatformIO Core ;
- le dépôt cloné avec ses bibliothèques incluses ;
- les deux Teensy clairement identifiés avant le flash.

Depuis la racine du dépôt :

```powershell
# Firmware du maître
pio run -e az1_master

# Firmware du clavier/contrôleur
pio run -d firmware_slave
```

Fichiers produits :

| Carte | Fichier |
| --- | --- |
| Maître | `.pio/build/az1_master/mdt_AZ1-MASTER_1_9_925.hex` |
| Contrôleur | `firmware_slave/.pio/build/teensy41/firmware.hex` |

## Flash des deux Teensy

Vérifier le port USB correspondant à chaque carte. Ne jamais déterminer la carte
uniquement d'après l'ordre d'apparition des ports série.

```powershell
# Maître
pio run -e az1_master -t upload

# Contrôleur
pio run -d firmware_slave -t upload
```

Les deux versions doivent être flashées ensemble, car elles partagent le même
contrat MIDI interne.

## Utilisation

1. Mettre les deux cartes sous tension avec le joystick relâché et centré.
2. Attendre l'affichage du menu sur les deux OLED du contrôleur.
3. Sélectionner **START DAW** avec l'encodeur 3.
4. Valider avec le bouton de menu prévu dans la matrice.
5. Jouer et vérifier que chaque pression produit une Note On puis une Note Off.
6. Pour quitter le mode DAW, maintenir le bouton de menu pendant 1,2 seconde.

En quittant le mode DAW, le contrôleur libère toutes les notes suivies et envoie
MIDI All Notes Off afin d'éviter les notes bloquées.

## Protections du clavier

- anti-rebond logiciel indépendant de 8 ms pour chaque touche ;
- suivi explicite de l'état des notes ;
- Note On et Note Off séparés ;
- All Notes Off lors d'un changement de mode ;
- calibration du centre du joystick au démarrage ;
- zone morte autour du centre du joystick ;
- absence de mise à jour OLED dans la section critique du scan musical ;
- conservation de la sentinelle matérielle `DUMMY = 31` ;
- diodes individuelles permettant les accords polyphoniques normaux.

## Vérification matérielle recommandée

Après chaque flash important :

1. tester toutes les touches individuellement ;
2. tester plusieurs accords de trois et quatre notes ;
3. vérifier les quatre encodeurs dans les deux directions ;
4. tester PLAY, STOP et RECORD ;
5. vérifier le retour du pitch bend au centre exact ;
6. redémarrer le maître seul et contrôler la resynchronisation en moins d'une
   seconde ;
7. vérifier qu'aucune note ne reste active après la sortie du mode DAW.

La procédure complète est maintenue dans [`docs/STATUS.md`](docs/STATUS.md).

## Organisation du dépôt

| Chemin | Contenu |
| --- | --- |
| `MicroDexed-touch/` | Firmware du maître et moteur audio |
| `firmware_slave/` | Firmware PlatformIO du clavier/contrôleur |
| `docs/` | Architecture, suivi et documentation générale |
| `third-party/` | Bibliothèques embarquées utilisées par le maître |
| `addon/` | Contenu et presets pour la carte SD |
| `release/` | Images de firmware publiées |
| `doc/` | Documents historiques et références amont |
| `stl/` | Fichiers liés au boîtier et à l'impression 3D |

## Dépannage rapide

### Les OLED fonctionnent mais aucun son ne sort

- vérifier que **START DAW** a été sélectionné ;
- vérifier que le maître utilise bien le firmware `az1_master` ;
- contrôler la masse commune et la liaison Serial1 ;
- tester la sortie USB MIDI du contrôleur pour séparer le clavier du maître.

### Une note reste bloquée

- quitter le mode DAW pour déclencher All Notes Off ;
- tester la coordonnée concernée dans le mode de diagnostic matériel ;
- rechercher un événement `DOWN` sans événement `UP` correspondant.

### Le pitch varie lorsque le joystick est relâché

- redémarrer sans toucher au joystick ;
- examiner sa valeur dans le mode de diagnostic ;
- vérifier mécaniquement son retour au centre.

### Un accord produit une note supplémentaire

Chaque touche possède une diode. Vérifier en priorité son orientation, une
soudure en pont ou une erreur de continuité sur les lignes et colonnes concernées.

## Sources de référence

- configuration du maître : [`platformio.ini`](platformio.ini) ;
- configuration du contrôleur :
  [`firmware_slave/platformio.ini`](firmware_slave/platformio.ini) ;
- broches et codes de la matrice :
  [`firmware_slave/src/slave/config.h`](firmware_slave/src/slave/config.h) ;
- comportement du contrôleur :
  [`firmware_slave/src/main.cpp`](firmware_slave/src/main.cpp).

## Projet amont et licences

Le firmware maître est basé sur
[MicroDexed-touch](https://codeberg.org/positionhigh/MicroDexed-touch), lui-même
issu des moteurs Dexed/MSFA. MicroDexed est distribué sous licence GPL v3 ; le
composant MSFA conserve sa licence Apache 2.0. Les bibliothèques tierces gardent
leurs licences respectives dans `third-party/`.

Le manuel et les informations de construction du projet amont restent disponibles
sur le [wiki MicroDexed-touch](https://codeberg.org/positionhigh/MicroDexed-touch/wiki/).
