"""Package and smoke-test a Linux x86-64 Release build using the selected Qt kit."""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from release import ROOT, publish_files, release_info, smoke_test

BUILD = ROOT / 'build/linux'


def run(*args, **kwargs):
    subprocess.run(args, check=True, **kwargs)


def stage(payload, qt):
    run('cmake', '--install', BUILD, '--strip', '--prefix', payload.parent / 'install')
    (payload.parent / 'install/bin').rename(payload)
    for name in ['LICENSE', 'THIRD_PARTY_NOTICES.md', 'CHANGELOG.md']:
        shutil.copy(ROOT / name, payload)
    shutil.copytree(ROOT / 'LICENSES', payload / 'LICENSES')
    for module in ['qml/QtQuick', 'qml/QtQml', 'qml/Qt', 'plugins/imageformats', 'plugins/tls',
                   'plugins/platforms', 'plugins/xcbglintegrations', 'plugins/platforminputcontexts']:
        shutil.copytree(qt / module, payload / module)
    (payload / 'qt.conf').write_text('[Paths]\nPrefix=.\nPlugins=plugins\nQmlImports=qml\n')
    # Resolve kit libraries for dynamically loaded QML modules and native plugins too.
    libs = payload / 'lib'
    libs.mkdir()
    binaries = [payload / 'akrion', payload / 'akrion-gui']
    for file in binaries + list(payload.rglob('*.so')):
        deps = subprocess.check_output(['ldd', file], text=True,
                                       env=dict(os.environ, LD_LIBRARY_PATH=str(qt / 'lib')))
        for soname, source in re.findall(r'(\S+) => (/.+?) \(0x', deps):
            if Path(source).is_relative_to(qt) and not (libs / soname).exists():
                shutil.copy(source, libs / soname)
    for file in binaries:
        run('patchelf', '--force-rpath', '--set-rpath', '$ORIGIN/lib', file)


def native_packages(temp, payload, version, tag, name):
    tree = temp / 'tree'
    shutil.copytree(payload, tree / 'opt/akrion')
    (tree / 'usr/bin').mkdir(parents=True)
    for exe in ('akrion', 'akrion-gui'):
        (tree / 'usr/bin' / exe).symlink_to('/opt/akrion/' + exe)
    applications = tree / 'usr/share/applications'
    applications.mkdir(parents=True)
    shutil.copy(ROOT / 'tools/akrion.desktop', applications)
    icons = tree / 'usr/share/icons/hicolor/scalable/apps'
    icons.mkdir(parents=True)
    shutil.copy(ROOT / 'tools/akrion.svg', icons)
    suffix = tag.partition('-')[2] if tag else '~dev'
    package_version = version + ('~' + suffix if suffix else '')
    deb = temp / (name + '.deb')
    control = tree / 'DEBIAN'
    control.mkdir()
    (control / 'control').write_text(f'''Package: akrion
Version: {package_version}-1
Architecture: amd64
Maintainer: Akrion contributors <noreply@github.com>
Depends: libc6 (>= 2.39), libstdc++6 (>= 14), libgl1, libegl1, libfontconfig1, libdbus-1-3, libxkbcommon-x11-0, libxcb-cursor0, libxcb-icccm4, libxcb-keysyms1, libxcb-xkb1, libxcb-shape0, libxcb-randr0, libxcb-sync1, libxcb-xfixes0, libxcb-shm0, libxcb-render0, libx11-xcb1, libsm6, libice6
Description: Serial capture, live waveforms and recording for embedded development
''')
    run('dpkg-deb', '--root-owner-group', '-Zgzip', '--build', tree, deb)
    shutil.rmtree(control)
    spec = temp / 'akrion.spec'
    spec.write_text(f'''%global debug_package %{{nil}}
%global __os_install_post %{{nil}}
%global __provides_exclude_from ^/opt/akrion/.*$
%global __requires_exclude ^lib(Qt6|icu).*$
Name: akrion
Version: {package_version}
Release: 1
Summary: Serial capture, live waveforms and recording
License: Apache-2.0
%description
Desktop workbench for embedded development.
%install
mkdir -p "%{{buildroot}}"
cp -a "{tree}/." "%{{buildroot}}/"
%files
/opt/akrion
/usr/bin/akrion
/usr/bin/akrion-gui
/usr/share/applications/akrion.desktop
/usr/share/icons/hicolor/scalable/apps/akrion.svg
''')
    run('rpmbuild', '--define', f'_topdir {temp}/rpm', '-bb', spec)
    rpm = temp / (name + '.rpm')
    next((temp / 'rpm/RPMS').rglob('*.rpm')).rename(rpm)
    return deb, rpm


def appimage(temp, payload, runtime, name):
    app = temp / 'AppDir'
    app.mkdir()
    shutil.copytree(payload, app / 'usr/bin')
    shutil.copy(ROOT / 'tools/akrion.svg', app)
    shutil.copy(ROOT / 'tools/akrion.desktop', app)
    (app / '.DirIcon').symlink_to('akrion.svg')
    launcher = app / 'AppRun'
    launcher.write_text('''#!/bin/sh
bin="$(dirname "$(readlink -f "$0")")/usr/bin"
if [ "$1" = --cli ]; then
    shift
    exec "$bin/akrion" "$@"
fi
exec "$bin/akrion-gui" "$@"
''')
    launcher.chmod(0o755)
    image = temp / (name + '.AppImage')
    run('mksquashfs', app, image, '-noappend', '-all-root', '-no-progress', '-offset', str(runtime.stat().st_size))
    with image.open('r+b') as stream:
        stream.write(runtime.read_bytes())
    image.chmod(0o755)
    return image


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tag', default='')
    parser.add_argument('--runtime', type=Path, required=True)
    args = parser.parse_args()
    version, tag, _ = release_info(BUILD, args.tag)
    name = f'Akrion-{tag or "dev-" + version}-linux-x64'
    with tempfile.TemporaryDirectory(dir=BUILD) as directory:
        temp = Path(directory)
        payload = temp / name
        stage(payload, Path(os.environ['QT_ROOT']))
        archive = temp / (name + '.tar.gz')
        run('tar', '-czf', archive, '-C', temp, name)
        deb, rpm = native_packages(temp, payload, version, tag, name)
        image = appimage(temp, payload, args.runtime, name)
        run('tar', '-xzf', archive, '-C', temp / 'install')
        run('dpkg-deb', '-x', deb, temp / 'deb')
        rpm_root = temp / 'unpacked'
        rpm_root.mkdir()
        with (temp / 'archive.cpio').open('w+b') as stream:
            run('rpm2cpio', rpm, stdout=stream)
            stream.seek(0)
            run('cpio', '-idm', stdin=stream, cwd=rpm_root)
        run(image, '--appimage-extract', cwd=temp, stdout=subprocess.DEVNULL)
        run(image, '--appimage-extract-and-run', '--cli', 'doctor', '--json',
            env=dict(os.environ, AKRION_HOME=str(temp / 'profile')))
        for kind, path in [('tar', temp / 'install' / name), ('deb', temp / 'deb/opt/akrion'),
                           ('rpm', rpm_root / 'opt/akrion'), ('appimage', temp / 'squashfs-root/usr/bin')]:
            smoke_test(path, BUILD / 'smoke' / kind, tag[1:] if tag else version)
        publish_files([archive, deb, rpm, image], BUILD / 'release')


if __name__ == '__main__':
    main()
