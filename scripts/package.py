"""Package the three verified local macOS bundles without installing anything."""
from pathlib import Path
import plistlib
import subprocess
import tempfile
import versioning

root = Path(__file__).resolve().parents[1]
build = root / 'build.noindex'
state = versioning.read_state()
versioning.check_current(state)
source = build / 'FET1176_artefacts/Release'
product = 'Heavy Venom FET'
targets = {
    f'AU/{product}.component': f'Library/Audio/Plug-Ins/Components/{product}.component',
    f'VST3/{product}.vst3': f'Library/Audio/Plug-Ins/VST3/{product}.vst3',
    f'Standalone/{product}.app': f'Applications/{product}.app',
}


def run(*args):
    subprocess.run(args, check=True)


def files(base):
    return {p.relative_to(base): p.read_bytes() for p in base.rglob('*') if p.is_file()}


notices = {
    'LICENSE': root / 'LICENSE',
    'JUCE-LICENSE.md': root / 'vendor/JUCE-9.0.5/LICENSE.md',
    'AGPL-3.0.txt': root / 'packaging/resources/AGPL-3.0.txt',
    'THIRD-PARTY-LICENSES.txt': root / 'packaging/resources/THIRD-PARTY-LICENSES.txt',
}


def verify(p):
    for name, original in notices.items():
        data = (p / 'Contents/Resources' / name).read_bytes()
        if not data or data != original.read_bytes():
            raise ValueError(f'{p}: missing or outdated {name}')
    run('codesign', '--verify', '--deep', '--strict', p)
    for arch in ('arm64', 'x86_64'):
        run('lipo', p / 'Contents/MacOS' / product, '-verify_arch', arch)
    meta = plistlib.loads((p / 'Contents/Info.plist').read_bytes())
    versioning.verify_bundle(meta, state)
    if meta['CFBundleIdentifier'] != 'studio.whitesnake.fet1176':
        raise ValueError(p)
    for key in ('CFBundleName', 'CFBundleDisplayName', 'CFBundleExecutable'):
        if meta.get(key) != product:
            raise ValueError(f'{p}: unexpected {key}')
    if p.suffix == '.component':
        entry, = meta['AudioComponents']
        if (entry['name'], entry['type'], entry['subtype'], entry['manufacturer']) != (
                f'WhiteSnake Studios: {product}', 'aufx', 'Fet7', 'Wsst'):
            raise ValueError(f'{p}: unexpected Audio Unit registration')
    return meta['CFBundleShortVersionString']


with tempfile.TemporaryDirectory(dir=build) as folder:
    temp = Path(folder)
    tree = temp / 'root'
    versions = set()
    for src, dst in targets.items():
        versions.add(verify(source / src))
        (tree / dst).parent.mkdir(parents=True, exist_ok=True)
        run('ditto', '--noextattr', source / src, tree / dst)
    if len(versions) != 1:
        raise ValueError(versions)
    version = versions.pop()
    manifest = temp / 'components.plist'
    run('pkgbuild', '--analyze', '--root', tree, manifest)
    bundles = plistlib.loads(manifest.read_bytes())
    if {e['RootRelativeBundlePath'] for e in bundles} != set(targets.values()):
        raise ValueError(bundles)
    for entry in bundles:
        entry['BundleIsRelocatable'] = False
        entry['BundleOverwriteAction'] = 'upgrade'
    manifest.write_bytes(plistlib.dumps(bundles))
    package = temp / f'HeavyVenomFET-{version}-macOS-Universal.pkg'
    run('pkgbuild', '--root', tree, '--component-plist', manifest, '--install-location', '/',
        '--version', version, '--identifier', 'studio.whitesnake.fet1176.installer', package)
    run('pkgutil', '--expand-full', package, temp / 'expanded')
    for src, dst in targets.items():
        extracted = temp / 'expanded/Payload' / dst
        if verify(extracted) != version or files(source / src) != files(extracted):
            raise ValueError(dst)
    versioning.check_current(state)
    (root / 'dist').mkdir(exist_ok=True)
    print(package.replace(root / 'dist' / package.name))
