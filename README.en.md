# Heavy Venom FET

[한국어](README.md) · **English** · WhiteSnake Studios

**1.0.0 · macOS 12 or later · Universal for Apple Silicon and Intel · AU / VST3 / Standalone**

Heavy Venom FET is a mono and stereo compressor inspired by the feedback design of the 1176 family. Drive the input to set the amount of compression. Shape the attack and sustain, then drag across the ratio buttons to hear how different combinations change the envelope and harmonics.

[Installation](docs/installation.md#installation-in-english) · [User guide in Korean](docs/user-guide.md) · [Controls](docs/controls.md) · [Measurements](docs/validation.md) · [Changelog](CHANGELOG.md)

[![Heavy Venom FET at 4:1 with the gain reduction meter active](docs/images/overview.png)](docs/images/retina.png)

## Install

In [**Releases · v1.0.0**](https://github.com/choi00608/Heavy-Venom-FET/releases/tag/v1.0.0), choose [`HeavyVenomFET-1.0.0-macOS-Universal.pkg`](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.0/HeavyVenomFET-1.0.0-macOS-Universal.pkg) for a system-wide installation of all three formats. To install individual formats for your account, extract the matching [`.tar.gz`](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.0/HeavyVenomFET-1.0.0-macOS-Universal.tar.gz) archive and follow the [manual installation steps](docs/installation.md#installation-in-english). The bundles are ad-hoc signed. The installer has no Developer ID signature or Apple notarization.

[SHA-256 checksums](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.0/SHA256SUMS.txt)

## Start with a track

1. In Logic Pro, open **Audio FX → Audio Units → WhiteSnake Studios → Heavy Venom FET** on an audio track.
2. Start at **4:1, Attack 4, Release 5, SC INT**. Turn up Input until the loudest notes produce about 3–6 dB of gain reduction.
3. Match the original level with Output and compare using BYPASS. Higher Attack and Release settings are faster. Lower Attack to let more of the transient through.
4. Click the mint value below or next to a knob, type a number and press Return. Use SAVE to store a preset and PRESETS to recall it.

## Explore the controls

- **Ratio** offers five single ratios, five adjacent combinations and All Buttons. Drag from 4:1 to 20:1 to engage all four classic ratios. Use 2:1 on its own. Right-click the bank to see all eleven modes.
- **Sidechain** accepts a mono or stereo track or bus in AU and VST3. Route the key in your DAW, then select **SC → EXT**. A silent key lets compression release. Select INT to return to the main signal. Standalone uses internal detection.
- **SC HPF** filters the detector at 60, 90 or 150 Hz. OFF passes the full detector signal. The filter leaves the main audio spectrum intact.
- **Meter** shows gain reduction or output level. The +8, +4 and +2 modes place 0 VU at −14, −18 and −20 dBFS RMS respectively. OFF only dims the meter.
- **Signal path** uses saturation at the input, gain reduction and output stages, with 4× oversampling and 48 samples of latency.

![External sidechain selected on the top bar](docs/images/external.png)

Version 1.0.0 retains the sound, parameter IDs and preset format of 0.1.11. See the [build instructions](docs/development.md), [release process](docs/releases.md) and [contribution guide](CONTRIBUTING.md).

WhiteSnake Studios developed Heavy Venom FET independently. The original code and documentation use the [MIT License](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md) for JUCE and its dependencies.
