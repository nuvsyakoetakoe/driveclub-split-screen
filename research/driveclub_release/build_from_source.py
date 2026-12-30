"""Build both native components and create the release payload in a staging directory."""
# Copyright (C) 2026 nuvsyakoetakoe. SPDX-License-Identifier: GPL-2.0-only
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile

from build_payload import ROOT, write_payload
from build_ui import build_ui
from install_driveclub_menu import prepare_payload
from ports import PORTS


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--assets', type=Path, required=True, help='Directory containing game.ndx')
    p.add_argument('--stock-launcher', type=Path, required=True, help='Original DriveClub.exe, port 0.5.1')
    p.add_argument('--vulkan-include', type=Path, required=True)
    p.add_argument('--port-source', type=Path, default=ROOT / 'driveclub-recomp-0.5.1-source.zip')
    p.add_argument('--zig', default='zig')
    p.add_argument('--output', type=Path, default=ROOT / 'output/driveclub-release-022-hotfix')
    args = p.parse_args()
    if hashlib.sha256(args.stock_launcher.read_bytes()).hexdigest() != PORTS['0.5.1']['DriveClub.exe']:
        p.error('The original 0.5.1 launcher is required.')
    native_dir = args.output.resolve()
    native_dir.mkdir(parents=True, exist_ok=True)
    render = ROOT / 'research/dc_render'
    launcher = ROOT / 'research/upstream/driveclub-042/launcher/setup'
    target = ['-target', 'x86_64-windows-gnu']
    subprocess.run([args.zig, 'rc', '/:auto-includes', 'gnu', '/fo', native_dir / 'launcher.res',
                    'Setup.rc'], cwd=launcher, check=True)
    subprocess.run([args.zig, 'c++', *target, '-std=c++17', '-Os', '-municode', '-Wl,--subsystem,windows',
                    render / 'experiments/native-menu/launcher.cpp', native_dir / 'launcher.res',
                    '-lshell32', '-luser32', '-ladvapi32', '-o', native_dir / 'DriveClub.exe'], check=True)
    subprocess.run([args.zig, 'cc', *target, '-O2', '-g', '-DNDEBUG', '-DDC_NATIVE_MENU',
                    '-DDC_FEEDBACK_QA', '-shared', '-I', args.vulkan_include.resolve(), '-I', render,
                    render / 'capture.c', '-luser32', '-lgdi32', '-o', native_dir / 'driveclub_split.dll'], check=True)
    previous = {version: json.loads(Path(__file__).with_name(name).read_bytes())
                for version, name in [('0.1.0', 'upgrade-010.json'), ('0.2.0', 'upgrade-020.json'),
                                       ('0.2.1-preview', 'upgrade-021.json'), ('0.2.1-rc.1', 'upgrade-021-rc1.json'),
                                       ('0.2.2-rc.1', 'upgrade-022-rc1.json'),
                                       ('0.2.2-rc.2', 'upgrade-022-rc2.json'),
                                       ('0.2.2-rc.3', 'upgrade-022-rc3.json'),
                                       ('0.2.2-rc.4', 'upgrade-022-rc4.json'),
                                       ('0.2.2-rc.5', 'upgrade-022-rc5.json'),
                                       ('0.2.2-rc.6', 'upgrade-022-rc6.json'),
                                       ('0.2.2-rc.7', 'upgrade-022-rc7.json'),
                                       ('0.2.2-local', 'upgrade-022-local.json'),
                                       ('0.2.2', 'upgrade-022.json'),
                                       ('0.2.3-test.1', 'upgrade-023-test1.json'),
                                       ('0.2.3-test.2', 'upgrade-023-test2.json'), ('0.1.0-dev', 'upgrade-dev.json')]}
    # The published 0.2.1 installer differed from its preview in these two binaries.
    previous['0.2.1'] = {
        **previous['0.2.1-preview'],
        'DriveClub.exe': '88173c05cb9f3f7ade79161263b1f4968a6116ce143651c6ff0640c50812eef4',
        'mods/split-screen/driveclub_split.dll': 'f20ff520b95d41f49cf0e27d55e7d79716f94dd8a77f79e6e61426855347136f',
    }
    with tempfile.TemporaryDirectory(dir=native_dir) as directory:
        stage = Path(directory)
        prepare_payload(args.assets, stage, native_dir)
        build_ui(args.port_source.resolve(), stage)
        paths = [p.relative_to(stage).as_posix() for p in stage.rglob('*') if p.is_file()]
        write_payload(native_dir / 'payload.zip', paths, lambda rel: (stage / rel).read_bytes(),
                      previous, args.assets, args.stock_launcher)


if __name__ == '__main__':
    main()
