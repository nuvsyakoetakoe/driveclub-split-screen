"""DRIVECLUB Split Screen 0.2.2 Hotfix offline installer for Windows."""
# Copyright (C) 2026 nuvsyakoetakoe. SPDX-License-Identifier: GPL-2.0-only
import argparse
import contextlib
import ctypes
import hashlib
import io
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from functools import lru_cache
from pathlib import Path
from zipfile import ZipFile

from driveclub_probe import inflate
from setup_text import translate

from port_update import TARGET, CATALOG, plan_port, read_port, keep_backup, check_game, check_running

BACKUP = 'mods/split-screen/DriveClub.stock.exe'
STAMP = 'mods/split-screen/installed.json'
VERSION = 'mods/split-screen/version.txt'
GRAPHICS = 'mods/global.rpk'
LAUNCHER = 'DriveClub.exe'


def require(condition, message):
    if not condition:
        raise ValueError(message)


def digest(path):
    if not path.exists():
        return None
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def unpack_asset(root, meta):
    with (root / meta['archive']).open('rb') as f:
        header = f.read(36)
        require(header[:4] == b'DATF' and header[32:] == b'CHNK', 'Unsupported game archive')
        count, block = struct.unpack_from('<II', header, 24)
        require(0 < block <= 16 << 20 and 0 < count < 4000000, 'Invalid archive table')
        sizes = struct.unpack('<%dI' % count, f.read(4 * count))
        require(f.read(4) == b'DATA', 'Missing archive data')
        offset, length = meta['offset'], meta['size']
        first, last = offset // block, (offset + length - 1) // block
        require(last < count, 'Different game archive revision')
        f.seek(sum(sizes[:first]), 1)
        blocks = []
        for size in sizes[first:last + 1]:
            require(size <= block + 32, 'Unsupported compressed block')
            blocks.append(inflate(f.read(size), block))
        start = offset % block
        return b''.join(blocks)[start:start + length]


def apply_recipe(base, recipe):
    f, out = io.BytesIO(recipe), io.BytesIO()
    while tag := f.read(1):
        if tag == b'C':
            offset, size = struct.unpack('<II', f.read(8))
            part = base[offset:offset + size]
        else:
            require(tag == b'L', 'Invalid package')
            size, = struct.unpack('<I', f.read(4))
            part = f.read(size)
        require(len(part) == size, 'Incomplete package or different game data')
        out.write(part)
    return out.getvalue()


def asset_roots(root):
    yield root
    ini = root / 'launcher.ini'
    if ini.is_file():
        raw = ini.read_bytes()
        encoding = 'utf-16' if raw.startswith((b'\xff\xfe', b'\xfe\xff')) else 'utf-8-sig'
        for line in raw.decode(encoding, errors='replace').splitlines():
            key, _, value = line.partition('=')
            if key.strip().lower() in ('base', 'update') and value.strip():
                yield root / value.strip().strip('"')


def owned_graphics(root, file_hash):
    """Only remove the exact graphics output produced by this build."""
    for base in ['data/graphics/global.rpk', 'mods/split-screen/default-mirrors.rpk']:
        path = root / base
        if not path.is_file():
            continue
        blob = bytearray(path.read_bytes())
        start, end = blob.find(b'<ViewportQuality>'), blob.find(b'</ViewportQuality>')
        for name, parent in [('TwoPlayer2D', 'OnePlayer2D'), ('TwoPlayer2DInCar', 'OnePlayer2DInCar'), ('TwoPlayer2DHQ', 'OnePlayer2DHQ')]:
            i = blob.find(('<Configuration name="%s"' % name).encode(), max(start, 0), end)
            j = blob.find(b'</Configuration>', i, end)
            if i < 0 or j < 0:
                break
            j += len(b'</Configuration>')
            profile = ('<Configuration name="%s" parent="%s"><General fieldOfViewScale="1.050000" '
                       'enableRearViewMirrorTextures="true"/><ScreenRush Rain2Enabled="false"/></Configuration>' % (name, parent)).encode()
            if len(profile) > j - i:
                break
            blob[i:j] = profile.ljust(j - i)
        else:
            if hashlib.sha256(blob).hexdigest() == file_hash:
                return True
    return False


def checked(root, relative):
    p = root / relative
    require(p.resolve() == p and p.is_relative_to(root), 'Linked or external path: ' + str(p))
    return p


def replace(path, blob, temporary):
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary.write_bytes(blob)
    os.replace(temporary, path)


def recover(root, tx, allowed):
    if not tx.exists():
        return
    require(tx.is_dir() and (tx / 'owner').is_file() and
            (tx / 'owner').read_bytes() == b'DC Split Screen v0.1.0',
            'Unexpected setup directory: ' + str(tx))
    journal = tx / 'plan.json'
    if journal.exists() and not (tx / 'done').exists():
        for n, (rel, old, new) in reversed(list(enumerate(json.loads(journal.read_bytes())))):
            require(rel in allowed, 'Unrecognized recovery path')
            p = checked(root, rel)
            actual = digest(p)
            if actual == old:
                continue
            require(actual == new, 'A file changed during recovery: ' + rel)
            if old is None:
                p.unlink()
            else:
                backup = tx / ('old-%d' % n)
                require(digest(backup) == old, 'Invalid recovery copy: ' + rel)
                replace(p, backup.read_bytes(), tx / 'restore.tmp')
    shutil.rmtree(tx)


def commit(root, tx, plan, allowed):
    if not plan:
        return
    tx.mkdir()
    (tx / 'owner').write_bytes(b'DC Split Screen v0.1.0')
    operations = []
    try:
        for n, (rel, old, blob) in enumerate(plan):
            p = checked(root, rel)
            require(digest(p) == old, 'File changed: ' + rel)
            if old is not None:
                shutil.copyfile(p, tx / ('old-%d' % n))
            new = None
            if blob is not None:
                (tx / ('new-%d' % n)).write_bytes(blob)
                new = hashlib.sha256(blob).hexdigest()
            operations.append((rel, old, new))
        replace(tx / 'plan.json', json.dumps(operations).encode(), tx / 'plan.tmp')
        for n, (rel, old, new) in enumerate(operations):
            p = checked(root, rel)
            require(digest(p) == old, 'File changed: ' + rel)
            if new is None:
                p.unlink()
            else:
                p.parent.mkdir(parents=True, exist_ok=True)
                os.replace(tx / ('new-%d' % n), p)
        for rel, _, new in operations:
            require(digest(checked(root, rel)) == new, 'Verification failed: ' + rel)
        (tx / 'done').touch()
    finally:
        recover(root, tx, allowed)


@contextlib.contextmanager
def exclusive(root):
    kernel = ctypes.WinDLL('kernel32', use_last_error=True)
    kernel.CreateMutexW.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_wchar_p]
    kernel.CreateMutexW.restype = ctypes.c_void_p
    tag = hashlib.sha256(str(root).casefold().encode()).hexdigest()
    handle = kernel.CreateMutexW(None, False, 'Local\\DCSplitSetup' + tag)
    error = ctypes.get_last_error()
    require(handle, 'Cannot open setup lock')
    try:
        require(error != 183, 'Another installer is open for this folder')
        yield
    finally:
        kernel.CloseHandle(ctypes.c_void_p(handle))


def run(root, operation, bundle, language='en', approved_port=None):
    root = root.resolve()
    require((root / LAUNCHER).is_file(), 'Select the folder containing DriveClub.exe')
    z = bundle
    manifest = json.loads(z.read('release.json'))
    hashes = {p: v['hash'] for p, v in manifest['files'].items()}
    changes_launcher = LAUNCHER in hashes
    allowed = set(hashes) | {STAMP, VERSION, GRAPHICS} | set(CATALOG)
    if changes_launcher:
        allowed.add(BACKUP)
    tx = checked(root, 'data/split-screen-setup-010.tmp')
    with exclusive(root):
        check_running(root)
        recover(root, tx, allowed)
        port = read_port(root)
        stock = CATALOG[LAUNCHER][port]
        updating = operation == 'install' and port != TARGET
        if updating:
            require(approved_port == port, 'Confirm the port update first.')
        for rel in allowed if updating else (set(hashes) | {STAMP, VERSION, GRAPHICS, BACKUP}):
            checked(root, rel)
        stamp = root / STAMP
        previous = json.loads(stamp.read_bytes()) if stamp.exists() else None
        if previous is not None:
            # An installer-only release can have identical game files.
            matches = {v for v, known in manifest['upgrade_from'].items() if known == previous}
            # Legacy previews wrote the base version to disk.
            matches.update(v.split('-')[0] for v in ('0.1.0-dev', '0.2.1-preview', '0.2.1-rc.1', '0.2.2-local') if v in matches)
            if previous == hashes:
                matches.add(manifest['version'])
            require(matches, 'A different Split Screen build is installed. Remove it with its own installer first.')
            if changes_launcher:
                require(digest(root / BACKUP) == stock, 'Original launcher backup is missing or changed')
        if operation == 'remove' and previous is None:
            print('Split Screen 0.2.2 Hotfix is not installed here.')
            return translate('Split Screen 0.2.2 Hotfix is not installed here.', language)
        plan = []
        def put(rel, blob):
            old = digest(root / rel)
            new = hashlib.sha256(blob).hexdigest() if blob is not None else None
            if old != new:
                plan.append((rel, old, blob))
        tag = (manifest['version'] + '\n').encode('ascii')
        require(not (root / VERSION).exists() or (previous and (root / VERSION).read_text(encoding='ascii').strip() in matches), 'Version marker conflict')
        for rel, expected in hashes.items():
            actual = digest(root / rel)
            if rel == LAUNCHER:
                require(actual == (previous[rel] if previous else stock), 'Unsupported or modified DriveClub.exe')
            elif previous is None:
                require(actual is None, 'Existing mod file: ' + rel)
            else:
                require(actual in (None, previous.get(rel)), 'Installed file has external changes: ' + rel)
        if operation == 'remove':
            if changes_launcher:
                put(LAUNCHER, (root / BACKUP).read_bytes())
                put(BACKUP, None)
            gh = digest(root / GRAPHICS)
            if gh and owned_graphics(root, gh):
                put(GRAPHICS, None)
            elif gh:
                print('Retained externally changed mods/global.rpk')
            for rel in hashes:
                if rel != LAUNCHER:
                    put(rel, None)
            for rel in (VERSION, STAMP):
                put(rel, None)
        else:
            if not changes_launcher:
                require(digest(root / LAUNCHER) == stock, 'Requires original DriveClub.exe from the selected port')
            check_game(root, port, digest)
            if previous is None:
                require(not (root / BACKUP).exists(), 'Existing launcher backup')
                require(not (root / GRAPHICS).exists(), 'Another mod owns mods/global.rpk')
            if previous is not None and digest(root / GRAPHICS):
                require(owned_graphics(root, digest(root / GRAPHICS)), 'Existing graphics overlay has changed')
            if updating:
                require(changes_launcher, 'Unexpected launcher patch')
                new_stock = plan_port(root, port, checked, digest, plan)
                put(BACKUP, new_stock)
            elif changes_launcher and not previous:
                put(BACKUP, (root / LAUNCHER).read_bytes())

            @lru_cache(None)
            def asset(name):
                if name == '@launcher':
                    require(changes_launcher, 'Unexpected launcher patch')
                    return (root / (BACKUP if previous else LAUNCHER)).read_bytes()
                if name is None:
                    return b''
                meta = manifest['assets'][name]
                for source in dict.fromkeys(asset_roots(root)):
                    try:
                        blob = unpack_asset(source, meta)
                    except (OSError, ValueError, struct.error, AssertionError, IndexError):
                        continue
                    if hashlib.sha256(blob).hexdigest() == meta['hash']:
                        return blob
                raise ValueError('Matching game data missing: ' + name + ' (' + meta['archive'] + ')')
            for rel in sorted(hashes, key=lambda r: r == LAUNCHER):
                blob = apply_recipe(asset(manifest['files'][rel]['asset']), z.read(rel + '.patch'))
                require(hashlib.sha256(blob).hexdigest() == hashes[rel], 'Verification failed: ' + rel)
                put(rel, blob)
            put(STAMP, json.dumps(hashes, indent=2).encode())
            put(VERSION, tag)
        if updating:
            backup = keep_backup(root, port, checked, digest, plan)
            check_running(root)
        commit(root, tx, plan, allowed)
        if operation == 'remove':
            print('Split Screen 0.2.2 Hotfix removed.' + (' Original launcher restored.' if changes_launcher else ''))
            message = translate('Split Screen removed.', language)
            if changes_launcher:
                message += ' ' + translate('Original launcher restored.', language)
            if gh and (root / GRAPHICS).is_file():
                message += '\n' + translate('Kept the modified mods/global.rpk file.', language)
            return message
        else:
            print('Split Screen 0.2.2 Hotfix installed and verified.')
            if updating:
                return translate('Port updated to 0.5.1. Split Screen installed. Open DriveClub.exe to play. Backup folder: ', language) + str(backup)
            return translate('Installation complete. Open DriveClub.exe and select Drive → Split Screen.', language)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('operation', nargs='?', choices=['install', 'remove'])
    parser.add_argument('--game', type=Path)
    parser.add_argument('--update-from', choices=['0.4.2', '0.5.0'], help='Consent to update this exact version to 0.5.1')
    args = parser.parse_args()
    approval = args.update_from
    root = args.game
    operation = args.operation
    interactive = operation is None
    language = 'en'
    if interactive:
        script = Path(__file__).with_name('setup-dialog.ps1').read_text(encoding='utf-8')
        dialog = subprocess.Popen(['powershell.exe', '-NoProfile', '-STA', '-Command', script],
                                  stdin=subprocess.PIPE, stdout=subprocess.PIPE, creationflags=subprocess.CREATE_NO_WINDOW)
        line = dialog.stdout.readline()
        if not line:
            dialog.communicate()
            if dialog.returncode:
                raise ValueError('Could not open Setup.')
            return
        selected = json.loads(line.decode('utf-8-sig'))
        operation, game = selected['operation'], Path(selected['file'])
        language = selected['language']
        approval = selected.get('approved')
        root = game.parent
    elif root is None:
        dialog = subprocess.run(['powershell.exe', '-NoProfile', '-STA', '-Command',
            "Add-Type -AssemblyName System.Windows.Forms; $f=New-Object System.Windows.Forms.OpenFileDialog; $f.Title='DRIVECLUB - Select DriveClub.exe'; $f.Filter='DriveClub.exe|DriveClub.exe'; if($f.ShowDialog() -eq 'OK'){[Console]::OutputEncoding=[Text.UTF8Encoding]::new($false);[Console]::Write($f.FileName)}"],
            capture_output=True, check=True)
        if not dialog.stdout:
            return
        root = Path(dialog.stdout.decode('utf-8-sig')).parent
    try:
        if interactive:
            require(game.name.casefold() == LAUNCHER.casefold(), 'Select DriveClub.exe.')
        try:
            with ZipFile(Path(__file__).with_name('payload.zip')) as z:
                message = run(root, operation, z, language, approval)
        finally:
            if interactive:
                dialog.communicate(b'1')
    except Exception as exc:
        if not interactive:
            raise
        title = 'Ошибка установки' if language == 'ru' else 'Setup error'
        ctypes.windll.user32.MessageBoxW(None, translate(str(exc), language), 'DRIVECLUB Split Screen — ' + title, 0x10)
        sys.exit(1)
    if interactive:
        ctypes.windll.user32.MessageBoxW(None, message, 'DRIVECLUB Split Screen 0.2.2 Hotfix', 0x40)


if __name__ == '__main__':
    try:
        main()
    except Exception as exc:
        if len(sys.argv) == 1:
            ctypes.windll.user32.MessageBoxW(None, str(exc), 'DRIVECLUB Split Screen — Setup error', 0x10)
        sys.exit('Setup: ' + str(exc))
