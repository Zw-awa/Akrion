"""Build a machine-wide Windows Installer package from the tested portable payload."""
from pathlib import Path
import re
import subprocess
import xml.etree.ElementTree as ET


def product_version(version, tag):
    # Windows Installer compares three numeric fields. Reserve 1000 builds per patch.
    major, minor, patch = map(int, version.split('.'))
    match = re.search(r'-(alpha|beta|rc)\.(\d+)$', tag)
    sequence = 999 if tag else 0
    if match:
        number = int(match[2])
        if not 1 <= number <= 299:
            raise ValueError('MSI prerelease numbers must be between 1 and 299')
        sequence = {'alpha': 0, 'beta': 300, 'rc': 600}[match[1]] + number
    if major > 255 or minor > 255 or patch > 64:
        raise ValueError('Version exceeds the MSI version range')
    return f'{major}.{minor}.{patch * 1000 + sequence}'


def build_msi(wix, payload, version, tag):
    label = tag or f'dev-{version}'
    root = ET.Element('Wix', xmlns='http://wixtoolset.org/schemas/v4/wxs')
    package = ET.SubElement(root, 'Package', Name=f'Akrion {label}', Manufacturer='Akrion contributors',
                            Version=product_version(version, tag), Scope='perMachine',
                            UpgradeCode='88D35A5E-2A25-4DA4-8E8D-C437CC72B15D')
    ET.SubElement(package, 'MajorUpgrade', Schedule='afterInstallInitialize',
                  DowngradeErrorMessage='A newer version of Akrion is installed.')
    ET.SubElement(package, 'MediaTemplate', EmbedCab='yes')
    programs = ET.SubElement(package, 'StandardDirectory', Id='ProgramFiles64Folder')
    install = ET.SubElement(programs, 'Directory', Id='INSTALLFOLDER', Name='Akrion')
    ET.SubElement(package, 'StandardDirectory', Id='ProgramMenuFolder')
    feature = ET.SubElement(package, 'Feature', Id='Workbench', Title='Akrion')
    directories = {payload: install}
    for index, path in enumerate(sorted(payload.rglob('*'))):
        parent = directories[path.parent]
        if path.is_dir():
            directories[path] = ET.SubElement(parent, 'Directory', Id=f'D{index}', Name=path.name)
            continue
        component = ET.SubElement(parent, 'Component', Id=f'C{index}', Guid='*')
        file = ET.SubElement(component, 'File', Id=f'F{index}', Source=str(path), KeyPath='yes')
        ET.SubElement(feature, 'ComponentRef', Id=f'C{index}')
        if path == payload / 'akrion-gui.exe':
            ET.SubElement(file, 'Shortcut', Id='StartMenu', Directory='ProgramMenuFolder',
                          Name='Akrion', Advertise='yes', WorkingDirectory='INSTALLFOLDER')
    source = payload.parent / 'Akrion.wxs'
    ET.ElementTree(root).write(source, encoding='utf-8', xml_declaration=True)
    output = payload.parent / (payload.name + '.msi')
    subprocess.run([wix, 'build', '-arch', 'x64', '-intermediateFolder', payload.parent / 'obj',
                    '-out', output, source], check=True)
    return output
