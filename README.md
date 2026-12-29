[Français](README.fr.md)

# Dub Spring

Algorithmic stereo LV2 spring-style reverb for a send/return or insert.

![Dub Spring in Carla](dub-spring_in_carla.png)

## Install

Extract `dub-spring-lv2-linux-x86_64.tar.gz` from the project's GitHub Releases page:

```sh
mkdir -p ~/.lv2
tar -xzf dub-spring-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

Or build from source on Debian/Ubuntu:

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

Rescan plugins and load Dub Spring on an effect return.

## Controls

- **Decay / Damping**: tail length and tone.
- **Drip**: resonant modes and spring dispersion.
- **Drive**: input saturation.
- **Width**: stereo spread.
- **Dry / Wet**: defaults to 100% wet for send/return use.
- **Output Level**: output trim.

### Presets

Select **Classic Spring**, **Short Drip**, **Deep Dub**, or **Bright Splash** in the host (such as Carla or Ardour). Presets are 100% wet for send/return use; lower **Dry / Wet** for an insert.

License: GPL-3.0-only. See [LICENSE](LICENSE).
