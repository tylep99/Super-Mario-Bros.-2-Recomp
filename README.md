# Super Mario Bros. 2 (USA, Rev 1) native recompilation

## Setup

Run [setup.exe](setup.exe). Choose the `.nes` file from anywhere on your device when prompted. Setup verifies that it is the supported **Super Mario Bros. 2 (USA, Rev 1)** ROM, then puts the game and a copy of the ROM in the `game` folder inside this project and creates a desktop shortcut. The ROM is not included in the installer; your original file is left where it is. Reinstalling preserves existing settings and saves. The installed `game\SMB2USA.exe` automatically uses the ROM beside it, so it can also be launched directly.

The game build is a native Windows recompilation using NESRecomp's cycle-accurate runtime. The selected ROM is checked against the revision used to generate the native code, so other regions or revisions are not accepted.

## In-game settings

Use the keyboard or mouse to navigate the launcher and in-game menus. Press **Escape** while playing to open the settings menu; use the arrow keys to move, **Enter** to select, and **Escape** or **Backspace** to go back. The game menus expose only Player 1 controls. Controller input still works in the game and can be assigned in **Controls**. In **Display**, choose **Fullscreen** to toggle fullscreen. Settings are saved in `config.ini` beside the game.

## Play from this project folder

```powershell
.\build\Release\SMB2USA.exe
```

## Rebuild

Requires Windows x64, Visual Studio 2022 C++ Build Tools, CMake 3.20+, Python 3.11+, and the `nesrecomp` source checkout in this folder.

```powershell
.\build_setup.ps1
```

The current port is an early baseline, not a complete playthrough audit. Native code coverage is profiled from the initial route; instructions outside the profiled set use the engine's interpreter.
