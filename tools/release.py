"""Shared desktop release validation and artifact handling."""
from datetime import date
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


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


def release_info(build, tag):
    version = (build / 'release-version.txt').read_text().strip()
    if tag and tag != 'v' + version:
        raise ValueError(f'Tag {tag} does not match the compiled version {version}')
    if '-' in version:
        tag = 'v' + version
    numeric = version.partition('-')[0]
    notes = release_notes((ROOT / 'CHANGELOG.md').read_text(encoding='utf-8'), numeric, tag)
    return numeric, tag, notes


def smoke_test(package, output, version):
    subprocess.run([sys.executable, ROOT / 'tests/deployed_smoke.py', package, output], check=True)
    doctor = json.loads((output / 'doctor.json').read_text(encoding='utf-8'))
    if doctor['version'] != version or '-8-Release' not in doctor['build']:
        raise ValueError(f'Unexpected version or build: {doctor}')
    for plugin in doctor['plugins']:
        manifest = package / 'bundled' / plugin['id'] / 'plugin.json'
        if json.loads(manifest.read_text(encoding='utf-8'))['version'] != version.partition('-')[0]:
            raise ValueError(f'Version mismatch in {manifest}')


def publish_files(assets, output):
    output.mkdir(exist_ok=True)
    for asset in assets:
        with asset.open('rb') as stream:
            digest = hashlib.file_digest(stream, 'sha256').hexdigest()
        asset.replace(output / asset.name)
        checksum = output / f'{asset.name}.sha256'
        checksum.write_text(f'{digest}  {asset.name}\n', encoding='ascii', newline='\n')
        print(f'{asset.name}  SHA256 {digest}')
