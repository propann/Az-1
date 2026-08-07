# Qualité du contrôleur Az-1

Ce document fixe les critères attendus pour considérer le contrôleur comme fiable
sur scène et en production. Une optimisation n'est acceptée que si elle préserve
le câblage et la matrice installés.

## Priorités temps réel

Dans l'ordre :

1. détection et libération des notes ;
2. transmission MIDI vers le maître ;
3. lecture des encodeurs et contrôleurs continus ;
4. commandes de transport ;
5. affichage OLED et diagnostics.

Un affichage ou un message de debug ne doit jamais retarder le scan musical.

## Garanties présentes dans le code

- scanner de matrice natif, indépendant de Control Surface ;
- Teensy 4.1 utilisé à sa fréquence normale de 600 MHz ;
- stabilisation électrique explicite de 40 µs après chaque changement de ligne ;
- anti-rebond indépendant de 8 ms pour chaque position ;
- aucun log série pendant le mode musical normal ;
- OLED mis à jour en dehors du scan de la matrice ;
- compteur par note pour les notes dupliquées dans `midiMap` ;
- mémorisation de la note réellement émise par chaque touche ;
- conservation correcte des pas lors d'une rotation rapide d'encodeur ;
- Note Off et All Notes Off de sécurité ;
- resynchronisation périodique des contrôleurs analogiques.

## Critères de validation matérielle

| Test | Critère de réussite |
| --- | --- |
| Touche unique | Un Note On et un Note Off, sans doublon |
| Accords | Aucun événement perdu sur des accords rapides de 3 à 6 notes |
| Notes dupliquées | Relâcher une touche ne coupe pas l'autre touche de même hauteur |
| Changement d'octave | Aucune note bloquée, même si une touche était maintenue |
| Encodeurs | Aucun pas perdu lors d'une rotation lente ou rapide |
| Charge OLED | Aucune variation audible ou note manquée pendant un rafraîchissement |
| Redémarrage maître | Contrôleurs resynchronisés en moins d'une seconde |
| Endurance | Aucun blocage ni note suspendue pendant au moins 30 minutes de jeu |

## Mesures à ajouter ultérieurement

- banc de test injectant automatiquement des combinaisons de matrice ;
- mesure logique du délai entre contact électrique et octet MIDI sur Serial1 ;
- compteur diagnostic des scans, événements et dépassements de buffer ;
- test de charge simultané : accords, quatre encodeurs, joystick et transport.

Ces mesures restent à développer. Elles ne sont pas présentées comme validées.
