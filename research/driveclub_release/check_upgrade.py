"""Exercise the frozen installer in disposable directories on Windows."""
# Copyright (C) 2026 nuvsyakoetakoe. SPDX-License-Identifier: GPL-2.0-only
from pathlib import Path
import argparse
import hashlib
import json
import shutil
import subprocess
import tempfile
from zipfile import ZipFile

from port_update import CATALOG, TARGET, read_port


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def test(args, version, path):
    with tempfile.TemporaryDirectory(prefix='DC-test-') as name:
        game = Path(name).resolve()
        with ZipFile(path) as archive:
            for rel, hashes in CATALOG.items():
                if hashes[version] is None:
                    continue
                dest = game / rel
                dest.parent.mkdir(parents=True, exist_ok=True)
                dest.write_bytes(archive.read('driveclub-recomp-' + version + '-win64/' + rel))
                assert digest(dest) == hashes[version], rel
        boot = game / 'data/prep/boot-linked.bin'
        boot.parent.mkdir(parents=True)
        shutil.copyfile(args.prep / boot.name, boot)
        saved = {'launcher.ini': 'base=' + str(args.assets.resolve()) + '\n',
                 'mods/split-screen/settings.ini': 'binding-test',
                 'data/user/savedata/test': 'save-test',
                 'mods/other.txt': 'keep'}
        for rel, text in saved.items():
            dest = game / rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_text(text, encoding='utf-8')

        def run(action, *extra, fail=False):
            result = subprocess.run([args.setup.resolve(), action, '--game', game, *extra], timeout=120)
            assert (result.returncode != 0) == fail, (version, action, extra, result.returncode)
            for rel, text in saved.items():
                assert (game / rel).read_text(encoding='utf-8') == text

        marker = game / 'version.txt'
        original = marker.read_bytes()
        marker.write_bytes(b'0.5.2')
        run('install', '--update-from', version, fail=True)
        assert marker.read_bytes() == b'0.5.2'
        marker.write_bytes(original)
        run('install', fail=True)
        run('install', '--update-from', '0.5.0' if version == '0.4.2' else '0.4.2', fail=True)
        assert read_port(game) == version
        changed = game / 'DriveClub.Native.exe'
        before = changed.read_bytes()
        changed.write_bytes(b'changed')
        run('install', '--update-from', version, fail=True)
        assert changed.read_bytes() == b'changed' and read_port(game) == version
        assert not (game / 'data/backups').exists()
        changed.write_bytes(before)
        run('install', '--update-from', version)
        assert read_port(game) == TARGET
        backup, = list((game / 'data/backups').glob('SplitScreen-*/backup.json'))
        for rel, record in json.loads(backup.read_bytes()).items():
            if record['before']:
                assert digest(backup.parent / rel) == record['before'], rel
        run('install')
        for rel, expected in json.loads((game / 'mods/split-screen/installed.json').read_bytes()).items():
            assert digest(game / rel) == expected, rel
        run('remove')
        for rel, hashes in CATALOG.items():
            assert digest(game / rel) == hashes[TARGET], rel
        assert not (game / 'mods/split-screen/installed.json').exists()
        print(version, '->', TARGET, 'passed', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('setup', type=Path)
    parser.add_argument('assets', type=Path, help='Game archives for 1.28')
    parser.add_argument('prep', type=Path, help='data/prep from a prepared 0.4.2 installation')
    parser.add_argument('zip042', type=Path)
    parser.add_argument('zip050', type=Path)
    args = parser.parse_args()
    test(args, '0.4.2', args.zip042)
    test(args, '0.5.0', args.zip050)
