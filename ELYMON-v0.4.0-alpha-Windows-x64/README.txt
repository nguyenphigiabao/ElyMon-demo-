ELYMON v0.4.0-alpha - Playable Demo (Windows x64)
==================================================

ELYMON is a 2D top-down open-world survival RPG. Explore six biomes that shift
over time, gather resources, craft tools, build a camp, hunt wildlife and level
up your elemental pet companion.

This is an early alpha demo. Expect rough edges, unbalanced numbers and bugs.


HOW TO START
------------
1. Extract the whole ZIP to any folder (for example your Desktop or Documents).
   Do not run the game from inside the ZIP window.
2. Open the extracted folder and double-click ELYMON.exe.
3. Choose New Game, pick a starter pet, type a name and play.

Nothing needs to be installed. Keep ELYMON.exe next to the "data" and "assets"
folders and the .dll files; the game will not start without them.

If Windows SmartScreen says "Windows protected your PC", click "More info" and
then "Run anyway". The demo is not code-signed.


SYSTEM REQUIREMENTS
-------------------
- Windows 10 or Windows 11, 64-bit
- A graphics card / driver with OpenGL 3.3 support
- About 10 MB of free disk space and 1 GB of RAM


CONTROLS
--------
WASD ............... Move
Left mouse ......... Use the item in hand (gather, attack, eat, shoot the bow)
1 - 9 .............. Select a hotbar slot (or click it)
Right mouse ........ Command your pet (move / attack)
Space .............. Recall your pet
Q / E / F / R ...... Pet skills (R is the Ultimate)
Ctrl + Q/E/F/R ..... Spend a Skill Point on that skill
Tab ................ Inventory
C .................. Crafting
B .................. Build menu (Spike, Wall, Windmill, Storage Chest)
G .................. Open a nearby Storage Chest
M .................. World Map
Esc ................ Pause menu / close windows
F11 ................ Fullscreen on / off


SAVING
------
- The game auto-saves every 60 seconds of play.
- Pause menu (Esc): "Save Game" and "Save & Return to Menu".
- Closing the window during a run also saves.
- Main Menu > Continue loads your game.
- There is one save slot. Starting a New Game asks before replacing it.
- Dying applies the death penalty (Level 1, inventory and Gold lost; your pet,
  buildings and chests are kept) and saves right away.

Save files are stored in:
    %LOCALAPPDATA%\ELYMON\
(paste that into the Explorer address bar to open it). "slot1.json" is your
save, "slot1.json.bak" the previous good one. Deleting that folder resets the game.

Settings (volume, fullscreen, UI scale...) are stored in the "saves" folder next
to ELYMON.exe. If the game is extracted to a read-only place such as
"Program Files", settings cannot be kept; extract it to a normal folder instead.


TROUBLESHOOTING
---------------
- The game does not start / a DLL is missing: extract the whole ZIP again and
  run ELYMON.exe from the extracted folder.
- Black window or crash at start: update your graphics driver.
- Low frame rate on a laptop: plug in the charger (Windows limits the speed on
  battery) and try lowering VFX Quality in Settings.


CREDITS AND LICENSES
--------------------
ELYMON (c) 2026 the ELYMON project owner. All rights reserved.
This demo is shared for play-testing. Please do not redistribute or sell it.

Pets, creatures, icons, effects and sounds were made for ELYMON (sounds are
synthesized by the game). The user interface uses the Segoe UI font installed
with Windows.

ELYMON uses third-party open-source software. See the LICENSES folder and
LICENSES\THIRD_PARTY_NOTICES.txt for their licenses.
