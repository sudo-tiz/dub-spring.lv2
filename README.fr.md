# Dub Spring

Réverbe stéréo LV2 au caractère ressort pour les sessions dub. Utilise-la en send/return ou en insert, puis mappe ses commandes sur ton contrôleur MIDI depuis le DAW.

[English](README.md)

## Installation

### Depuis une release

Télécharge `dub-spring-lv2-linux-x86_64.tar.gz` depuis la page GitHub Releases du projet, puis extrais l’archive dans ton dossier de plugins LV2 :

```sh
mkdir -p ~/.lv2
tar -xzf dub-spring-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

### Depuis les sources

Sous Debian ou Ubuntu :

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

Rescanne les plugins dans ton DAW et charge **Dub Spring** sur un retour d’effet.

## Commandes

- **Decay** — longueur de la traîne
- **Damping** — assombrit la traîne
- **Drip** — règle la dispersion du caractère ressort
- **Drive** — sature le signal qui entre dans la réverbe
- **Width** — largeur stéréo
- **Dry / Wet** — réglé à 100 % wet par défaut pour un usage send/return

Sous licence GPL-3.0-only. Voir [LICENSE](LICENSE).
