DRIVECLUB Split Screen 0.2.2 Hotfix

Original mod by nuvsyakoetakoe.
Copyright © 2026 nuvsyakoetakoe.

Race on one PC with two players. Player 1 uses the upper screen and player 2
uses the lower screen. Each player chooses a car.

Requirements

Windows x64, CUSA00003 with game update 1.28 and a configured DRIVECLUB port
0.4.2, 0.5.0 or 0.5.1. Start a normal race once before installation.
The game itself is not included.

With output and render resolution both set to Default, the mod reserves
336 MiB more game memory at startup for split-screen mirrors. Your
resolution settings and the port's higher memory profiles stay unchanged.

Offline installation

1. Close the game and launcher. Extract the mod ZIP to a separate folder.
2. Open SplitScreen-Setup.exe, click Install and select your DriveClub.exe.
3. On 0.4.2 or 0.5.0, choose Update and install to upgrade the whole port
   to 0.5.1. Cancel leaves it untouched. On 0.5.1 only the mod is installed.
   Newer and unknown versions are left alone.
4. Open the same DriveClub.exe without administrator privileges.
   The Windows launcher shows "+ SPLIT SCREEN MOD 0.2.2 HOTFIX" next to the
   port version. This identifies the installed mod, even before you play.
   Keep Setup for removal.

If Split Screen is missing or the player and device fields are blank, check
that "Run as administrator" is off for both the shortcut and DriveClub.exe.
An elevated launch can prevent Vulkan from finding the local mod layer.
No system-wide registry changes are required. If the problem
persists, attach logs/launcher.log and the latest logs/driveclub_*.log to
your bug report.

The installer includes the official 0.5.1 Windows ZIP. No download is needed.
Settings and saves stay in place. Replaced files are backed up under
data/backups/SplitScreen-*. Removing the mod leaves port 0.5.1 installed.
VR and frame generation are untested. Source/ includes both source archives.

Language

Setup opens in English. Select Русский in the language list for Russian.
In the game, Split Screen uses Russian when the launcher’s game language is
Russian and English for every other selection. You can change the game
language between launches without reinstalling. The game's own screens
continue to use the selected game language.

First race

Select DRIVECLUB (cars) and open Drive → Split Screen. Split Screen is
unavailable in DRIVECLUB Bikes. In Split Screen settings, choose the player
names and keyboard bindings. Assign each player a connected device by name.
Use a keyboard and a gamepad, or two gamepads (including Xbox and DualSense). Select Race, choose the country, track, weather and event
settings, then select Play. Player 1 chooses a car and its paint or livery, then player 2 does the same.

Under Split Screen settings → Transmission, select each player by name and
choose Automatic or Manual. Both default to Automatic. To shift up / down,
use the top / left face buttons (Y / X on Xbox, Triangle / Square on
DualSense). In Manual, the right shoulder button changes the camera. The default keyboard
bindings are R / F for WASD and numpad + / − for the arrow layout. Both keys
can be reassigned.

Removal

Close the game and launcher. Open SplitScreen-Setup.exe, click Uninstall
and select the same DriveClub.exe. Setup restores the original launcher.
Your saves and Split Screen player settings are kept.

Warranty

This mod is provided “as is”, without any warranty that it will work on your system.

License and source code

The original Split Screen code is licensed under the GNU General Public
License, version 2 only (GPL-2.0-only). See COPYING.txt for the terms.
Source/ contains the source archive and build instructions. DRIVECLUB and
its game assets belong to their respective rights holders. Third-party
components retain their own copyright notices and licenses.

SDL3 is used for controller input under the zlib license. Copyright (C)
1997-2026 Sam Lantinga. See Notices/SDL3.txt for the original license.
The mod uses SDL3.dll supplied by the port.
