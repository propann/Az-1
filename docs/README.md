# Documentation Az-1

Ce dossier rassemble les documents actifs du projet. Chaque information doit
avoir une seule source de référence afin d'éviter les versions contradictoires.

## Documents actifs

| Document | Rôle | Mise à jour attendue |
| --- | --- | --- |
| [`STATUS.md`](STATUS.md) | État réel, validations et prochaines actions | Après chaque changement fonctionnel ou essai matériel |
| [`ARCHITECTURE.md`](ARCHITECTURE.md) | Architecture des deux Teensy et contrat MIDI | Lors d'un changement d'interface ou de responsabilité |
| [`CONTROLLER_QUALITY.md`](CONTROLLER_QUALITY.md) | Exigences temps réel et critères de validation du contrôleur | Lors d'une optimisation du chemin musical |
| [`CONTROLLER_FEATURES.md`](CONTROLLER_FEATURES.md) | Menus OLED et fonctions musicales du contrôleur | Lors de l'ajout d'une fonction utilisateur |
| [`IDEES.md`](IDEES.md) | Idées mises en attente, sans engagement de réalisation | Lorsqu'une idée est ajoutée, évaluée ou promue |
| [`HARDWARE_HACK.md`](HARDWARE_HACK.md) | Notes historiques sur les adaptations matérielles | Seulement après vérification physique |
| [`../firmware_slave/docs/KEYBOARD.md`](../firmware_slave/docs/KEYBOARD.md) | Clavier, matrice, protections et protocole du contrôleur | Lors d'un changement du firmware contrôleur |
| [`../firmware_slave/docs/README_HARDWARE.md`](../firmware_slave/docs/README_HARDWARE.md) | Broches et câblage installé | Uniquement avec une révision matérielle validée |
| [`../CHANGELOG.md`](../CHANGELOG.md) | Historique chronologique des changements | Avec chaque modification publiée |

## Niveaux de validation

- **Idée** : proposition conservée pour plus tard, hors périmètre actif.
- **À étudier** : faisabilité non démontrée ; aucune modification autorisée.
- **Développé** : code présent et compilé, mais pas encore validé physiquement.
- **Validé matériel** : essai reproductible effectué sur les deux Teensy.
- **Publié** : changement intégré dans une version ou une branche de référence.

Une compilation réussie ne doit jamais être présentée comme une validation
matérielle.

## Règles documentaires

1. Le câblage Az-1 installé et `midiMap` restent les références matérielles.
2. Une idée ne doit pas apparaître dans `STATUS.md` comme une tâche engagée.
3. Toute modification fonctionnelle met à jour `STATUS.md` et `CHANGELOG.md`.
4. Les noms de broches et commandes de compilation doivent être copiés depuis le
   code actif, pas depuis un projet externe.
5. Les documents historiques placés dans `doc/` ne remplacent pas cette
   documentation active.
