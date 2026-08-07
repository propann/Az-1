# Az-1 — état d'avancement

Dernière mise à jour : 7 août 2026.

Ce fichier décrit l'état réellement présent dans la branche de développement.
Une fonction n'est considérée comme validée sur le matériel qu'après un essai
avec les deux Teensy flashés.

## État général

| Domaine | État | Validation |
| --- | --- | --- |
| Firmware maître MicroDexed-touch | Opérationnel | Compilation `az1_master` réussie |
| Firmware clavier/contrôleur | Opérationnel | Compilation `teensy41` réussie |
| Câblage et matrice 5 x 14 | Figés | Affectations conservées à l'identique |
| Liaison interne MIDI | Corrigée | Revue du code et compilation réussies |
| Test complet sur les deux cartes | À faire | Nécessite le matériel flashé |
| Documentation principale | À jour | Architecture, clavier et matériel alignés |

## Fonctionnel dans le code

- liaison Serial1 à 2 000 000 bauds sur les deux Teensy ;
- MIDI brut uniquement sur la liaison interne ;
- notes, pitch bend et modulation sur le canal 1 ;
- protocole privé du panneau sur le canal 16 ;
- décodage des encodeurs relatifs `0x01` (+1) et `0x41` (-1) ;
- commandes Play, Stop et Record reçues par le maître ;
- cutoff, résonance, réverbération et volume pilotés par les quatre encodeurs ;
- Active Sensing toutes les 300 ms ;
- resynchronisation joystick/modulation toutes les secondes ;
- anti-rebond indépendant de 8 ms et suivi des notes actives ;
- All Notes Off lors de la sortie du mode DAW ;
- quatre branches d'écran, une par encodeur ;
- scanner natif à 600 MHz sans logs dans le chemin musical ;
- suivi robuste des notes dupliquées et des changements d'octave ;
- conservation de l'amplitude des rotations rapides d'encodeur.
- menus court/long, quatre profils EEPROM et démarrage automatique ;
- vélocité fixe, split, layer, gammes, accords, sustain et arpégiateur ;
- raccourcis des boutons physiques vers les pages du maître ;
- Panic sur CONTROL + STOP.

## Matériel immuable

Les broches, les cinq lignes, les quatorze colonnes et le contenu de `midiMap`
sont les références du matériel Az-1 installé. Ils ne doivent pas être remplacés
par le câblage d'un autre projet ou d'un LMN-3 officiel.

## Validation matérielle restante

1. Flasher le maître avec le build `az1_master`.
2. Flasher le contrôleur avec le build `firmware_slave`.
3. Démarrer les cartes dans les deux ordres possibles et vérifier le son.
4. Contrôler Note On/Off pour chaque touche et plusieurs accords simultanés.
5. Vérifier le retour exact du pitch bend au centre.
6. Tourner les quatre encodeurs dans les deux directions et contrôler les quatre
   paramètres correspondants sur le maître.
7. Tester Play, Stop et Record.
8. Débrancher/rebrancher uniquement l'alimentation du maître et confirmer que le
   joystick et la modulation se resynchronisent en moins d'une seconde.
9. Exécuter les essais de charge décrits dans
   [`CONTROLLER_QUALITY.md`](CONTROLLER_QUALITY.md).

## Prochaines améliorations possibles

- afficher l'état de la liaison maître sur un OLED ;
- associer explicitement les boutons SETTINGS, TRACKS, MIXER et PLUGINS aux pages
  correspondantes du maître ;
- ajouter un banc de tests MIDI automatisés sans modifier le matériel ;
- produire des binaires de release seulement après validation sur les deux cartes.

Les propositions hors périmètre actif sont conservées séparément dans
[`IDEES.md`](IDEES.md). Elles ne constituent pas des tâches planifiées.

## Règle de mise à jour

Après chaque évolution, mettre à jour ce fichier, `CHANGELOG.md` et la
documentation technique concernée. Ne marquer « validé matériel » qu'après un
essai physique reproductible.
