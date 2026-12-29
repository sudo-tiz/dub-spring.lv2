[English](README.md)

# Dub Spring

Réverbe stéréo LV2 algorithmique au caractère ressort, en insertion ou en envoi/retour.

![Dub Spring dans Carla](dub-spring_in_carla.png)

## Installation

Télécharger `dub-spring-lv2-linux-x86_64.tar.gz` depuis GitHub Releases, puis l’extraire :

```sh
mkdir -p ~/.lv2
tar -xzf dub-spring-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

Ou compiler depuis les sources sous Debian/Ubuntu :

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

Actualiser les plugins et charger Dub Spring sur un retour d’effet.

## Commandes

- **Decay / Damping** : durée et tonalité de la traîne.
- **Drip** : modes résonants et dispersion du ressort.
- **Drive** : saturation de l’entrée.
- **Width** : largeur stéréo.
- **Dry / Wet** : réglé à 100 % d’effet par défaut pour un usage en envoi/retour.
- **Output Level** : niveau de sortie.

### Presets

Sélectionner **Classic Spring**, **Short Drip**, **Deep Dub** ou **Bright Splash** dans l’hôte (par exemple Carla ou Ardour). Les presets sont réglés à 100 % d’effet pour un envoi/retour ; diminuer **Dry / Wet** en insertion.

Licence : GPL-3.0-only. Voir [LICENSE](LICENSE).
