# Third-party notices

## JUCE 9.0.5

Heavy Venom FET uses JUCE by Raw Material Software Limited. The JUCE framework modules are available under the [GNU AGPLv3](https://www.gnu.org/licenses/agpl-3.0.en.html) or the [JUCE 9 commercial licence](https://juce.com/legal/juce-9-licence/). The project's [MIT License](LICENSE) applies to its original code and documentation. JUCE and the components it bundles retain their own licences.

- [Framework licence and notices at tag 9.0.5](https://github.com/juce-framework/JUCE/blob/9.0.5/LICENSE.md)
- [Dependencies and licences in the JUCE SPDX inventory](https://github.com/juce-framework/JUCE/blob/9.0.5/JUCE.spdx.json)
- [Source archive used by the build](https://github.com/juce-framework/JUCE/archive/refs/tags/9.0.5.tar.gz)
- Archive SHA-256 `d92207f51ba728d3d195b6d5e93ecd049717a915fc250ff6844c32ea7272315a`

The [setup script](scripts/setup_juce.sh) restores the SDK under `vendor/JUCE-9.0.5/`. The repository excludes that local copy.

## macOS distribution notices

The AU, VST3 and Standalone builds from 1.0.2 include four files in each bundle’s `Contents/Resources/` directory. They accompany both the installer and manual installation archive.

- [LICENSE](LICENSE) covers the project's original code and documentation.
- `JUCE-LICENSE.md` reproduces the [JUCE framework notice](https://github.com/juce-framework/JUCE/blob/9.0.5/LICENSE.md).
- [AGPL-3.0.txt](packaging/resources/AGPL-3.0.txt) is the [GNU AGPLv3 text](https://www.gnu.org/licenses/agpl-3.0.txt) for reference. Its inclusion does not select a licensing option for a distributor.
- [THIRD-PARTY-LICENSES.txt](packaging/resources/THIRD-PARTY-LICENSES.txt) contains the third-party copyright notices, licence terms and acknowledgements for the combined distribution.

## Components in the macOS build

The inventory was checked against the shared code and the three format targets in the JUCE 9.0.5 Release build. It includes dependencies compiled from source even when the linker can discard unused code. System frameworks provided by macOS and tools used only to build or test the product are outside this inventory.

| Use | Component | Licence or status |
|---|---|---|
| VST3 | Steinberg VST3 SDK 3.8.0 | MIT |
| VST3 | PreSonus Plug-In Extensions | Public domain |
| AU | Apple AudioUnitSDK 1.1.0 | Apache-2.0 |
| Compression | zlib 1.3.2 | Zlib |
| Text | HarfBuzz 15.0.0 | MIT modern variant with individual file notices |
| Text | SheenBidi 2.9.0 | Apache-2.0 |
| Graphics | LunaSVG 3.5.0, PlutoVG 1.3.2 | MIT |
| Images | libpng 1.6.58, IJG jpeglib 10.0, libwebp 1.6.0 | libpng-2.0, IJG, BSD-3-Clause respectively |
| Audio | FLAC 1.5.0, libogg 1.3.6, libvorbis 1.3.7 | BSD-3-Clause |
| Audio | Opus 1.6.1, opusfile 0.12-59-g6dfd29e, libopusenc 0.3 | BSD family, including file-specific notices |

This software is based in part on the work of the Independent JPEG Group.

Portions of this software are copyright © 1996–2020 The FreeType Project (https://freetype.org). All rights reserved.

The combined notices also cover the [FreeType licence](https://freetype.org/license.html) for portions of PlutoVG, stb, [Unicode data](https://www.unicode.org/license.txt), HarfBuzz contributions, sheredom/json.h, LPC code by Jutta Degener and Carsten Bormann, and additional codec terms. The Apache licence text is shared by AudioUnitSDK and SheenBidi. Their upstream JUCE modification notes are included.

Distributors must check their eligibility under the applicable [JUCE 9 agreement](https://juce.com/legal/juce-9-licence/) or meet the [GNU AGPLv3](https://www.gnu.org/licenses/agpl-3.0.html) requirements for the combined work and corresponding source. The project’s MIT licence does not grant rights to third-party components.

## Product references

Heavy Venom FET is an independent WhiteSnake Studios project. References to hardware, plug-in formats and host applications identify the design inspiration or compatibility tests. Their names and trademarks belong to their respective owners.
