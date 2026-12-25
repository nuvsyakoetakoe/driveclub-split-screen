"""Build the offline installer with the verified upstream Windows archive."""
# Copyright (C) 2026 nuvsyakoetakoe. SPDX-License-Identifier: GPL-2.0-only
from pathlib import Path
import argparse
import hashlib
import subprocess
import sys
from port_update import ARCHIVE_SHA, ARCHIVE

src = Path(__file__).resolve().parent
root = src.parents[1]
build = root / 'output/driveclub-release-021-offline'
parser = argparse.ArgumentParser()
parser.add_argument('archive', type=Path)
args = parser.parse_args()
archive = args.archive.resolve()
with archive.open('rb') as f:
    if hashlib.file_digest(f, 'sha256').hexdigest() != ARCHIVE_SHA:
        parser.error('Expected the verified v0.5.1 Windows ZIP.')
if archive.name != ARCHIVE:
    parser.error('Expected ' + ARCHIVE)
cmd = [sys.executable, '-m', 'PyInstaller', '--onefile', '--windowed', '--noupx', '--noconfirm',
       '--name', 'SplitScreen-Setup', '--paths', str(src.parent), '--specpath', str(build),
       '--distpath', str(build / 'dist'), '--workpath', str(build / 'build')]
for path in [build / 'payload.zip', src / 'setup-dialog.ps1', src / 'port-files.json', archive]:
    cmd += ['--add-data', str(path) + ';.']
subprocess.run(cmd + [str(src / 'setup.py')], check=True, cwd=root)
