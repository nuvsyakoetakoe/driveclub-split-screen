"""Assemble the public files from the frozen Windows installer."""
import hashlib
import argparse
import importlib.metadata
import json
from pathlib import Path
import sys
from zipfile import ZIP_DEFLATED, ZIP_STORED, ZipFile
from source_archive import create_source


here = Path(__file__).resolve().parent
root = here.parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--stock-launcher', action='store_true')
parser.add_argument('--port-source', type=Path)
args = parser.parse_args()
stock = args.stock_launcher
version = '0.1.0' if stock else '0.2.2-hotfix'
output = root / 'publish/driveclub-split-screen' / version
build = root / ('output/driveclub-release-010' if stock else 'output/driveclub-release-022-hotfix')
if stock:
    output = output / 'stock-launcher'
    build = build / 'stock-launcher'
output.mkdir(parents=True, exist_ok=True)
suffix = '-Stock-Launcher' if stock else ''
archive = output / f'DRIVECLUB-Split-Screen-{version}-Windows-x64{suffix}.zip'
readme = (here / ('README-stock-ru.txt' if stock else 'README-ru.txt')).read_text(encoding='utf-8').replace('\n', '\r\n').encode('utf-8-sig')
(output / 'README-ru.txt').write_bytes(readme)
if not stock:
    if not args.port_source:
        parser.error('Supply --port-source with the upstream v0.5.1 source ZIP.')
    with ZipFile(args.port_source) as upstream:
        if upstream.comment != b'05956cca6ca1df887628b6bec75b942277236f25' or upstream.testzip():
            parser.error('Expected upstream v0.5.1 source archive.')
    source = output / f'Source/DRIVECLUB-Split-Screen-{version}-source.zip'
    create_source(root, source)

with ZipFile(archive, 'w', ZIP_DEFLATED, compresslevel=9) as z:
    if not stock:
        english = (here / 'README-en.txt').read_text(encoding='utf-8').replace('\n', '\r\n').encode('utf-8-sig')
        (output / 'README-en.txt').write_bytes(english)
        z.writestr('README-en.txt', english)
    z.writestr('README-ru.txt', readme)
    if stock:
        for name, action in [('Install.cmd', 'install'), ('Uninstall.cmd', 'remove')]:
            z.writestr(name, '@echo off\r\nsetlocal\r\n"%~dp0SplitScreen-Setup.exe" ' + action +
                       ' %*\r\nset "result=%errorlevel%"\r\npause\r\nexit /b %result%\r\n')
    z.write(build / 'dist/SplitScreen-Setup.exe', 'SplitScreen-Setup.exe', ZIP_STORED)
    if not stock:
        z.write(source, 'Source/' + source.name)
        z.write(args.port_source, 'Source/driveclub-recomp-0.5.1-source.zip', ZIP_STORED)
        z.writestr('Notices/DRIVECLUB-port.txt',
                   'DRIVECLUB Recomp v0.5.1 (Windows x64) by the upstream authors.\n'
                   'https://github.com/OverkillLabs3/driveclub-recomp/releases/tag/v0.5.1\n'
                   'The installer contains the unmodified upstream Windows ZIP.\n'
                   'Source: Source/driveclub-recomp-0.5.1-source.zip\n'
                   'See LICENSE, THIRD_PARTY_NOTICES.txt and licenses in the port folder.\n'
                   'Split Screen replaces the launcher and saves the original for removal.\n')
        z.write(here / 'COPYING.txt', 'COPYING.txt')
        z.write(here / 'Notices/SDL3.txt', 'Notices/SDL3.txt')
    python_license = next(Path(sys.base_prefix) / name for name in ('LICENSE_PYTHON.txt', 'LICENSE.txt')
                          if (Path(sys.base_prefix) / name).is_file())
    z.write(python_license, 'Notices/Python.txt')
    dist = importlib.metadata.distribution('PyInstaller')
    license_file = next(f for f in dist.files if str(f).endswith('/licenses/COPYING.txt'))
    z.write(dist.locate_file(license_file), 'Notices/PyInstaller.txt')
    for meta in (Path(sys.prefix) / 'conda-meta').glob('*.json'):
        info = json.loads(meta.read_bytes())
        if info['name'] in {'libffi', 'openssl', 'libzlib', 'zlib', 'libmpdec',
                            'xz', 'liblzma', 'bzip2', 'vc14_runtime', 'vs2015_runtime', 'ucrt'}:
            package = Path(sys.prefix) / 'pkgs' / meta.stem / 'info/licenses'
            for license_file in package.rglob('*'):
                if license_file.is_file():
                    z.write(license_file, f"Notices/{info['name']}/{license_file.relative_to(package).as_posix()}")
with ZipFile(archive) as z:
    assert z.testzip() is None
checksum = hashlib.sha256(archive.read_bytes()).hexdigest()
(output / 'SHA256SUMS.txt').write_text(f'{checksum}  {archive.name}\n', encoding='ascii')
print(archive, archive.stat().st_size, checksum)
