# Super Mario Bros. 2 (USA, Rev 1) Recompilation

<a href="https://recomplauncher.com/game/super-mario-bros-2-recomp"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

This project builds a native Windows version of **Super Mario Bros. 2 (USA, Rev 1)** with the cycle-accurate NESRecomp runtime. The port is an early baseline: native code has been generated from an initial route, while code outside the profiled set runs through the runtime interpreter. It has not been audited for a complete playthrough.

RecompLauncher Easy Setup is supported in the Windows portable release. Select your own supported `.nes` ROM in RecompLauncher; it verifies the ROM and launches the game. The ROM is not included. You can also use the installer below.

## Install and play

Run [`setup.exe`](setup.exe) and select your own `.nes` ROM when prompted. Setup verifies that the file is the supported USA Rev 1 revision, installs the game under `game`, copies the ROM there, and creates a desktop shortcut. The ROM is not included. Your source ROM stays where it is, and reinstalling preserves the existing `config.ini` and save files.

You can also launch `game\SMB2USA.exe` directly. The launcher starts `SMB2USA-native.exe` with the ROM beside it. Other regions and revisions are not supported by this build.

## Controls and settings

Use the keyboard or mouse to navigate the launcher and in-game menus. While playing, press **Escape** to open settings. Use the arrow keys to move, **Enter** to select, and **Escape** or **Backspace** to go back.

The settings menu exposes Player 1 controls. Controllers also work in game and can be assigned under **Controls**. Under **Display**, choose **Fullscreen** to toggle fullscreen. Settings are stored in `config.ini` beside the installed game.

## Build from source

### Requirements

- Windows x64
- Visual Studio 2022 C++ Build Tools
- CMake 3.20 or newer
- Python 3.11 or newer
- The NESRecomp source checkout in the `nesrecomp` folder
- The supported Super Mario Bros. 2 (USA, Rev 1) ROM in the project root

The ROM is an input to generation and is not distributed by this project. Keep your own lawful copy of it.

### Build

From PowerShell in this project folder, run:

```powershell
.\build_setup.ps1
```

This configures and builds the native game and then packages `setup.exe` and a portable Windows zip at `build\Super-Mario-Bros-2-Recomp-v0.1.4-windows-x64.zip`. The zip contains the game files and `recomplauncher.json`; do not include your ROM in the release. The launcher executable is written to `build\Release\SMB2USA.exe`.

To configure or build only the game manually:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

CMake expects the ROM at `Super Mario Bros. 2 (USA) (Rev 1).nes` and NESRecomp at `nesrecomp`. Override `NESRECOMP_ROOT` or `NESRECOMP_ROM` at configure time if your checkouts or ROM are elsewhere.
