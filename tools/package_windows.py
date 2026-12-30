"""Build the Windows downloads from tools/qt.ps1 deploy -Ninja output."""
import argparse
from datetime import date
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / 'build' / 'qt-ninja'


def release_notes(changelog, version, tag):
    if tag and not re.fullmatch(rf'v{re.escape(version)}(?:-(?:alpha|beta|rc)\.[1-9][0-9]*)?', tag):
        raise ValueError(f'{tag} does not match v{version} or a numbered prerelease')
    label = tag[1:] if tag else 'Unreleased'
    sections = re.split(r'^## ', changelog, flags=re.MULTILINE)[1:]
    matches = [s for s in sections if s.startswith(f'[{label}]')]
    if len(matches) != 1:
        raise ValueError(f'Expected one changelog section for [{label}]')
    heading, _, body = matches[0].partition('\n')
    if tag:
        prefix = f'[{label}] - '
        if not heading.startswith(prefix) or not body.strip():
            raise ValueError(f'Expected a dated, non-empty entry for [{label}]')
        date.fromisoformat(heading[len(prefix):])
    return body.strip() + '\n'


def smoke_test(package, output, version):
    subprocess.run([sys.executable, ROOT / 'tests/deployed_smoke.py', package, output], check=True)
    doctor = json.loads((output / 'doctor.json').read_text(encoding='utf-8'))
    if doctor['version'] != version or '-8-Release' not in doctor['build']:
        raise ValueError(f'Unexpected version or build: {doctor}')
    for plugin in doctor['plugins']:
        manifest = package / 'bundled' / plugin['id'] / 'plugin.json'
        if json.loads(manifest.read_text(encoding='utf-8'))['version'] != version:
            raise ValueError(f'Version mismatch in {manifest}')


def build_setup(compiler, payload, version, label):
    # The uninstaller removes only files that shipped in this build.
    files = sorted(payload.rglob('*'), reverse=True)
    instructions = payload.parent / 'remove.nsh'
    with instructions.open('w', encoding='utf-8-sig') as script:
        for path in files:
            command = 'RMDir' if path.is_dir() else 'Delete'
            relative = str(path.relative_to(payload)).replace('$', '$$')
            script.write(f'{command} "$INSTDIR\\{relative}"\n')
    setup = payload.with_name(f'{payload.name}-setup.exe')
    subprocess.run([compiler, '/V2', '/INPUTCHARSET', 'UTF8', f'/DVERSION={version}', f'/DLABEL={label}',
                    f'/DOUTPUT={setup}', f'/DPAYLOAD={payload}', f'/DREMOVE_FILES={instructions}',
                    ROOT / 'tools/windows.nsi'], check=True)
    installed = payload.parent / 'Installed Akrion'
    # NSIS takes the rest of the command line after /D= as an unquoted path.
    subprocess.run(f'"{setup}" /S /D={installed}', check=True, timeout=120)
    smoke_test(installed, BUILD / 'smoke/setup', version)
    marker = installed / 'user-file.txt'
    marker.write_text('keep', encoding='utf-8')
    subprocess.run(f'"{installed / "Uninstall.exe"}" /S _?={installed}', check=True, timeout=120)
    remaining = set(installed.rglob('*')) - {installed / 'Uninstall.exe'}
    if remaining != {marker}:
        raise RuntimeError(f'Unexpected files after uninstall: {remaining}')
    return setup


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tag', default='')
    parser.add_argument('--makensis', default='makensis.exe')
    args = parser.parse_args()
    tag = args.tag
    cache = (BUILD / 'CMakeCache.txt').read_text(encoding='utf-8')
    version = re.search(r'^CMAKE_PROJECT_VERSION:STATIC=(.+)$', cache, re.MULTILINE)[1]
    notes = release_notes((ROOT / 'CHANGELOG.md').read_text(encoding='utf-8'), version, tag)
    name = f'Akrion-{tag or "dev-" + version}-windows-x64'
    stage = BUILD / 'stage' / 'Akrion'
    with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
        temp = Path(tmp)
        archive = temp / f'{name}.zip'
        with ZipFile(archive, 'w', compression=ZIP_DEFLATED) as bundle:
            for path in sorted(stage.rglob('*')):
                if path.is_file():
                    bundle.write(path, Path(name) / path.relative_to(stage))
            for license_name in ('LGPL-3.0-only.txt', 'GPL-3.0-only.txt'):
                bundle.write(ROOT / 'LICENSES' / license_name, Path(name) / 'LICENSES' / license_name)
            bundle.write(ROOT / 'CHANGELOG.md', Path(name) / 'CHANGELOG.md')
        with ZipFile(archive) as bundle:
            bundle.extractall(temp)
        payload = temp / name
        smoke_test(payload, BUILD / 'smoke/zip', version)
        setup = build_setup(args.makensis, payload, version, tag or f'dev-{version}')
        output = BUILD / 'release'
        output.mkdir(exist_ok=True)
        for asset in (archive, setup):
            with asset.open('rb') as stream:
                digest = hashlib.file_digest(stream, 'sha256').hexdigest()
            asset.replace(output / asset.name)
            checksum = output / f'{asset.name}.sha256'
            checksum.write_text(f'{digest}  {asset.name}\n', encoding='ascii', newline='\n')
            print(f'{asset.name}  SHA256 {digest}')
        (output / 'notes.md').write_text(notes, encoding='utf-8', newline='\n')


if __name__ == '__main__':
    main()
