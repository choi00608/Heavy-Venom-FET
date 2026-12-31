"""Check the shipped macOS notices against JUCE's inventory and all three bundles."""
import hashlib
import json
from pathlib import Path
import sys

root = Path(__file__).resolve().parents[1]
sdk = root / 'vendor/JUCE-9.0.5'
resources = root / 'packaging/resources'
licences = resources / 'THIRD-PARTY-LICENSES.txt'
agpl = resources / 'AGPL-3.0.txt'
packages = json.loads((sdk / 'JUCE.spdx.json').read_text())['packages']
inventory = {p['name']: p for p in packages}
text = ' '.join(licences.read_text().split())


def require(fragment):
    if ' '.join(fragment.split()) not in text:
        raise ValueError(f'Missing third-party notice: {fragment[:72]}')


# Audited macOS dependencies. Recheck the compiler input lists on SDK changes.
for name in ('VST3 SDK', 'pslextensions', 'AudioUnitSDK', 'SheenBidi', 'zlib',
             'HarfBuzz', 'LunaSVG', 'PlutoVG', 'libpng', 'jpeglib', 'libwebp',
             'FLAC', 'libogg', 'libvorbis', 'Opus', 'opusfile', 'libopusenc'):
    package = inventory[name]
    version = package['versionInfo']
    require(name if version == 'NOASSERTION' else f'{name} {version}')
    folder = sdk / package['sourceInfo'].split('Vendored at ')[1].split(' in the JUCE')[0]
    if not folder.is_dir():
        raise ValueError(f'Cannot locate {name} sources at {folder}')
    for source in folder.iterdir():
        if source.name in {'LICENSE', 'LICENSE.txt', 'COPYING', 'PATENTS', 'LICENSE_PLEASE_READ.txt'}:
            require(source.read_text())

for fragment in ('This software is based in part on the work of the Independent JPEG Group.',
                 'Xiph.Org Foundation', 'Jutta Degener and Carsten Bormann',
                 'PreSonus Software Ltd.', 'sheredom/json.h', 'Grigori Goronzy',
                 'Zilong Tan', 'Sean Barrett', '--- end of FTL.TXT ---', 'UNICODE LICENSE V3'):
    require(fragment)

if hashlib.sha256(agpl.read_bytes()).hexdigest() != '0d96a4ff68ad6d4b6f1f30f713b18d5184912ba8dd389f86aa7710db079abcb0':
    raise ValueError('AGPL-3.0.txt differs from the published GNU text')

bundles = [Path(arg) for arg in sys.argv[1:]]
if {p.suffix for p in bundles} != {'.app', '.component', '.vst3'}:
    raise ValueError('Expected AU, VST3 and Standalone bundles')
for bundle in bundles:
    for source in (root / 'LICENSE', sdk / 'LICENSE.md', licences, agpl):
        name = 'JUCE-LICENSE.md' if source.name == 'LICENSE.md' else source.name
        if (bundle / 'Contents/Resources' / name).read_bytes() != source.read_bytes():
            raise ValueError(f'Incorrect {name} in {bundle}')
