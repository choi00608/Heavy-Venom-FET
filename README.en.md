# Heavy Venom FET

[한국어](README.md) · **English** · WhiteSnake Studios

An 1176-style FET compressor for mono and stereo tracks.

**v1.0.2 · macOS 12 or later · Apple Silicon / Intel · AU / VST3 / Standalone**

[System-wide installer (.pkg)](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.2/HeavyVenomFET-1.0.2-macOS-Universal.pkg) · [Individual formats (.tar.gz)](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.2/HeavyVenomFET-1.0.2-macOS-Universal.tar.gz) · [SHA-256](https://github.com/choi00608/Heavy-Venom-FET/releases/download/v1.0.2/SHA256SUMS.txt) · [Installation](docs/installation.md#installation-in-english)

[![Heavy Venom FET 1.0.2](docs/images/overview.png)](docs/images/retina.png)

## Features

| Feature | Details |
|---|---|
| Controls | Input, Output, Attack and Release with direct numeric entry |
| Ratio | 2:1, 4:1, 8:1, 12:1, 20:1, [five multi-button combinations and All Buttons](docs/user-guide.md#ratio-복수-선택) |
| Sidechain | Internal detection in all formats. External mono or stereo track and bus inputs in AU and VST3 |
| Detector high-pass filter | Off, 60 Hz, 90 Hz, 150 Hz |
| VU meter | GR, +8, +4, +2, Off |
| Signal processing | Saturation at the input, gain reduction and output stages, 4× oversampling and 48 samples of latency |
| Settings | User presets shared across formats and host automation in AU and VST3 |

## Documentation in Korean

[User guide](docs/user-guide.md) · [Parameters](docs/controls.md) · [Measurements](docs/validation.md) · [Changelog](CHANGELOG.md) · [Build and test](docs/development.md) · [Releases](docs/releases.md) · [Contributing](CONTRIBUTING.md)

## Signing and licences

The bundles are ad-hoc signed. The installer has no Developer ID signature or Apple notarization.

- Original code and documentation — [MIT License](LICENSE)
- JUCE 9.0.5 — AGPLv3 or the JUCE commercial licence. [JUCE and third-party notices](THIRD_PARTY_NOTICES.md)

Beginning with build 1.0.2, each format includes the [third-party licence texts](packaging/resources/THIRD-PARTY-LICENSES.txt) in `Contents/Resources/`.
