# Firmware du contrôleur Az-1

Ce dossier contient le firmware du **Teensy 4.1 contrôleur**, pas celui du moteur
audio. Il scanne le clavier et les commandes fixes, pilote les deux écrans OLED
et transmet les événements MIDI au Teensy maître.

Le firmware maître se trouve dans `../MicroDexed-touch/`. L'architecture des
deux cartes est décrite dans
[`../docs/ARCHITECTURE.md`](../docs/ARCHITECTURE.md) et le brochage fixe dans
[`docs/KEYBOARD.md`](docs/KEYBOARD.md).

Compiler depuis la racine du dépôt avec :

```powershell
pio run -d firmware_slave
```

Ne pas flasher cette image sur le Teensy maître ni sur un contrôleur dont le
câblage n'a pas été vérifié avec `src/slave/config.h`.

## Règle du projet

Ce firmware suit uniquement le matériel Az-1 installé. Ne pas importer le
brochage, la matrice ou l'ordre des encodeurs d'un autre projet. En cas d'écart
entre un document et la machine, mesurer le matériel avant toute correction.

## Dependencies

- [U8g2](https://github.com/olikraus/u8g2)
- bibliothèque Encoder fournie par l'environnement Teensy ;
- [PlatformIO](https://platformio.org/)

Le firmware est distribué sous la licence présente dans ce dossier.

