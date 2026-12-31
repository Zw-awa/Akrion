"""Build the Windows downloads from tools/qt.ps1 deploy -Ninja output."""
import argparse
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

from msi import build_msi
from release import ROOT, publish_files, release_info, smoke_test

BUILD = ROOT / 'build' / 'qt-ninja'


def build_setup(compiler, payload, version, label, display_version):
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
    smoke_test(installed, BUILD / 'smoke/setup', display_version)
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
    parser.add_argument('--wix', default='wix.exe')
    parser.add_argument('--install-msi', action='store_true', help='Test a machine-wide install on a clean Windows runner')
    args = parser.parse_args()
    version, tag, notes = release_info(BUILD, args.tag)
    display_version = tag[1:] if tag else version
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
        smoke_test(payload, BUILD / 'smoke/zip', display_version)
        setup = build_setup(args.makensis, payload, version, tag or f'dev-{version}', display_version)
        msi = build_msi(args.wix, payload, version, tag)
        if args.install_msi:
            import os
            installed = Path(os.environ['ProgramFiles']) / 'Akrion'
            if installed.exists():
                raise RuntimeError(f'Existing installation at {installed}')
            subprocess.run(['msiexec', '/i', msi, '/qn', '/norestart'], check=True, timeout=240)
            try:
                smoke_test(installed, BUILD / 'smoke/msi', display_version)
            finally:
                subprocess.run(['msiexec', '/x', msi, '/qn', '/norestart'], check=True, timeout=240)
            if installed.exists():
                raise RuntimeError('MSI uninstall left files behind')
        else:
            image = temp / 'admin'
            subprocess.run(['msiexec', '/a', msi, '/qn', f'TARGETDIR={image}'], check=True, timeout=240)
            smoke_test(image / 'PFiles64/Akrion', BUILD / 'smoke/msi', display_version)
        output = BUILD / 'release'
        publish_files([archive, setup, msi], output)
        (output / 'notes.md').write_text(notes, encoding='utf-8', newline='\n')


if __name__ == '__main__':
    main()
