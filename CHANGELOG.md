# Journal des changements

Les changements propres au projet Az-1 sont consignés ici. Le journal
du code tiers reste dans les répertoires concernés.

## Non publié — 7 août 2026

### Corrigé

- suppression de la limitation héritée à 24 MHz et de la dépendance Control
  Surface inutilisée dans le contrôleur ;
- suppression des logs série dans le chemin critique du scan musical ;
- suivi par compteur des hauteurs présentes plusieurs fois dans la matrice ;
- mémorisation de la note émise afin de garantir le bon Note Off après une
  transposition ;
- transmission de la magnitude des rotations rapides d'encodeur ;
- uniformisation du nom du projet en `Az-1`, y compris l'environnement
  PlatformIO `az1_master` et le firmware `AZ1-MASTER` ;
- alignement de Serial1 à 2 000 000 bauds entre le clavier et le maître ;
- isolation des commandes du panneau sur le canal MIDI privé 16 ;
- prévention des modifications accidentelles du second moteur Dexed ;
- conversion correcte des encodeurs relatifs depuis la valeur courante ;
- gestion maître de Play, Stop et Record ;
- suppression de l'ancien handshake texte sur le flux MIDI brut ;
- resynchronisation périodique du joystick et de la modulation après démarrage.

### Ajouté

- critères professionnels de qualité et de validation du contrôleur ;
- index de documentation et registre professionnel des idées mises en attente ;
- remplacement du README amont en anglais par une documentation complète du
  projet Az-1 en français ;
- MIDI Active Sensing toutes les 300 ms sur la liaison interne ;
- menus OLED organisés en quatre branches ;
- changement d'octave avec CONTROL + encodeur 1 ;
- protections clavier : anti-rebond, suivi Note On/Off et All Notes Off ;
- documentation d'architecture, de clavier et d'état d'avancement.

### Contraintes confirmées

- câblage Az-1 figé ;
- matrice de boutons inchangée ;
- aucune reprise du câblage officiel LMN-3.

### Validation

- compilation PlatformIO du firmware clavier réussie ;
- compilation PlatformIO de l'environnement maître `az1_master` réussie ;
- validation physique complète encore à effectuer sur les deux Teensy.
