# Registre des idées Az-1

Ce document conserve les pistes intéressantes qui ne font pas partie du travail
actuel. Leur présence ici ne signifie ni décision de réalisation, ni modification
du matériel, ni engagement de calendrier.

## Processus

Une idée peut passer par les états suivants :

```text
IDÉE -> À ÉTUDIER -> ACCEPTÉE -> PLANIFIÉE -> RÉALISÉE
                 \-> REFUSÉE
```

Avant de promouvoir une idée, il faut préciser son besoin musical, son impact sur
le matériel figé, son coût en broches et ressources, ainsi que sa méthode de test.

## ID-001 — Audio du contrôleur vers le maître

| Champ | Valeur |
| --- | --- |
| Statut | Idée mise en attente |
| Priorité | Non définie |
| Périmètre actuel | Hors périmètre |
| Décision | Ne pas modifier le firmware pour le moment |

### Intention

Permettre au Teensy contrôleur d'envoyer un flux audio au Teensy maître, tout en
conservant la synchronisation MIDI. Cela pourrait transformer le contrôleur en
source sonore, lecteur d'échantillons ou processeur supplémentaire.

### Première analyse, non validée

- la liaison Serial1 actuelle pourrait théoriquement transporter un flux PCM
  mono compressé ou à débit limité, mais il faudrait remplacer le MIDI brut par
  un protocole multiplexé et protéger strictement la latence des notes ;
- une liaison I2S offrirait une meilleure qualité, mais ses broches standard sont
  en conflit avec la matrice ou les encodeurs du contrôleur ;
- l'USB Audio fournirait davantage de débit, au prix d'une liaison et d'un
  firmware USB Host supplémentaires ;
- le contrôleur ne possède actuellement aucune source audio logicielle ou entrée
  analogique conditionnée prévue pour cette fonction.

### Conditions avant réouverture

1. Terminer la validation matérielle MIDI et clavier actuelle.
2. Définir précisément la source audio et son usage musical.
3. Confirmer les fils réellement présents entre les deux cartes.
4. Prouver qu'aucune broche de la matrice figée ne doit être déplacée.
5. Réaliser un prototype isolé avant toute intégration dans la branche principale.

## Modèle pour une nouvelle idée

```markdown
## ID-XXX — Titre

| Champ | Valeur |
| --- | --- |
| Statut | Idée mise en attente |
| Priorité | Non définie |
| Périmètre actuel | Hors périmètre |
| Décision | Aucune modification pour le moment |

### Intention

### Contraintes connues

### Conditions avant réouverture
```
