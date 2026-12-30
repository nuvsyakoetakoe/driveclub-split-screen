"""Offline upgrade of verified Windows x64 port releases."""
# Copyright (C) 2026 nuvsyakoetakoe. SPDX-License-Identifier: GPL-2.0-only
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
from zipfile import ZipFile

from ports import PORTS

TARGET = '0.5.1'
VERSIONS = ('0.4.2', '0.5.0', TARGET)
ARCHIVE = 'driveclub-recomp-0.5.1-win64.zip'
ARCHIVE_SHA = 'b035edc8ee0fd5e3c56fcf0ff1090304128f4d7daac07a931e13b1d80e595823'
HERE = Path(__file__).resolve().parent
CATALOG = {rel: dict(zip(VERSIONS, values, strict=True))
           for rel, values in json.loads((HERE / 'port-files.json').read_bytes()).items()}


def read_port(root):
    path = root / 'version.txt'
    if path.resolve() != path or not path.is_file():
        raise ValueError('Missing port version.txt')
    version = path.read_text(encoding='utf-8-sig').strip()
    if version not in VERSIONS:
        raise ValueError('Unknown or newer port. No downgrade is available: ' + version)
    return version


def check_running(root):
    command = r"""
    $r=$env:DC_SETUP_FOLDER+'\'
    foreach($p in Get-Process -Name DriveClub,DriveClubGame,DriveClub.Launcher,DriveClub.SplitLauncher,DriveClub.Backend,DriveClub.Native -ErrorAction SilentlyContinue) {
        if($p.Path -and $p.Path.StartsWith($r,[StringComparison]::OrdinalIgnoreCase)){exit 1}
    }
    exit 0
    """
    result = subprocess.run(['powershell.exe', '-NoProfile', '-NonInteractive', '-Command', command],
                            env=dict(os.environ, DC_SETUP_FOLDER=str(root)), check=False,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    if result.returncode:
        raise ValueError('Close DRIVECLUB and its launcher before continuing.')


def check_game(root, port, digest):
    runtime = 'runtime/DriveClubGame.exe'
    if digest(root / runtime) != CATALOG[runtime][port]:
        raise ValueError('Unsupported game runtime')
    # The launcher rebuilds the prepared game on first start after an update.
    # A reinstall before that start still sees the previous BBPROBE6 cache.
    boot = 'data/prep/boot-linked.bin'
    known = {PORTS[TARGET][boot]}
    if port in ('0.4.2', '0.5.0'):
        known = {PORTS['0.4.2'][boot]}
    elif port == TARGET:
        known.add(PORTS['0.4.2'][boot])
    if digest(root / boot) not in known:
        raise ValueError('Start a normal race in the selected port once, then close the game.')


def plan_port(root, port, checked, digest, plan):
    # Use only the 457 known files, never extract arbitrary ZIP member names.
    # The mod supplies the entry point, so save the new stock one for uninstall.
    prefix = ARCHIVE[:-4] + '/'
    with (HERE / ARCHIVE).open('rb') as stream:
        if hashlib.file_digest(stream, 'sha256').hexdigest() != ARCHIVE_SHA:
            raise ValueError('Invalid bundled port archive')
        stream.seek(0)
        with ZipFile(stream) as z:
            if sorted(z.namelist()) != sorted(prefix + n for n in CATALOG):
                raise ValueError('Invalid bundled port archive')
            for rel, hashes in CATALOG.items():
                target = hashes[TARGET]
                if rel != 'DriveClub.exe':
                    old = digest(checked(root, rel))
                    if old == target:
                        continue
                    if old is not None and old != hashes[port]:
                        raise ValueError('Modified port file: ' + rel)
                blob = z.read(prefix + rel)
                if hashlib.sha256(blob).hexdigest() != target:
                    raise ValueError('Verification failed: ' + rel)
                if rel == 'DriveClub.exe':
                    launcher = blob
                else:
                    plan.append((rel, old, blob))
    return launcher


def keep_backup(root, port, checked, digest, plan):
    # Keep a separate copy beyond the automatic transaction rollback.
    folder = checked(root, 'data/backups')
    needed = sum((root / rel).stat().st_size * 2 if old else 0 for rel, old, _ in plan)
    needed += sum(len(blob) for _, _, blob in plan if blob)
    if shutil.disk_usage(root).free < needed + (64 << 20):
        raise ValueError('Not enough space for the update and backup.')
    folder.mkdir(parents=True, exist_ok=True)
    backup = Path(tempfile.mkdtemp(prefix='SplitScreen-' + port + '-', dir=folder))
    records = {}
    for rel, old, blob in plan:
        records[rel] = {'before': old, 'after': hashlib.sha256(blob).hexdigest() if blob is not None else None}
        if old is not None:
            dest = checked(backup, rel)
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(checked(root, rel), dest)
            if digest(dest) != old:
                raise ValueError('Invalid recovery copy: ' + rel)
    (backup / 'backup.json').write_text(json.dumps(records, indent=2), encoding='utf-8')
    return backup
