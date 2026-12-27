# Dub Spring

A stereo, spring-style LV2 reverb for dub sessions. Use it on a send/return or as an insert, and map its controls from your DAW to a MIDI controller.

[Français](README.fr.md)

## Install

### From a release

Download `dub-spring-lv2-linux-x86_64.tar.gz` from the project's GitHub Releases page and extract it into your LV2 plugin directory:

```sh
mkdir -p ~/.lv2
tar -xzf dub-spring-lv2-linux-x86_64.tar.gz -C ~/.lv2
```

### Build from source

On Debian or Ubuntu:

```sh
sudo apt install build-essential pkg-config lv2-dev
make install
```

Rescan plugins in your DAW and load **Dub Spring** on an effect return.

## Controls

- **Decay** — reverb tail length
- **Damping** — darkens the tail
- **Drip** — adjusts spring-style dispersion
- **Drive** — saturates the input to the tank
- **Width** — stereo spread
- **Dry / Wet** — defaults to 100% wet for send/return use

Licensed under GPL-3.0-only. See [LICENSE](LICENSE).
