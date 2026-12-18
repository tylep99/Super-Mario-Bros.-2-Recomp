# Super Mario Bros. 2 (USA, Rev 1) Recompilation

<a href="https://recomplauncher.com/game/super-mario-bros-2-recomp"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

A native Windows recompilation of **Super Mario Bros. 2 (USA, Rev 1)** using the cycle-accurate NESRecomp runtime. This project includes a graphical launcher, an in-game menu, controller support, configurable controls and display settings, runtime save-state support, and Recomp Achievements integration.

The recompilation is an early baseline, not a completed playthrough-verified port. Native code is generated from profiled game code; other code can run through the runtime interpreter. Only the USA Rev 1 ROM is supported by the current RecompLauncher profile.

**Current version: v0.4.0** (includes Recomp Achievements 3)

## Install and play

**Install and launch the game through [RecompLauncher](https://recomplauncher.com) only.** Find this recomp in RecompLauncher and follow Easy Setup, selecting your own **Super Mario Bros. 2 (USA, Rev 1) `.nes` ROM** when prompted. RecompLauncher verifies the ROM and manages installation and updates.

The game ROM is not included. Use a copy you are legally entitled to use. Other regions, revisions, and file formats are not supported by the current profile. Do not run a separate installer or install from a portable ZIP; RecompLauncher is the supported player installation method.

## Features

- RecompLauncher Easy Setup for the supported USA Rev 1 `.nes` ROM.
- **Recomp Achievements v3**: event-based achievements, Beaten and Mastered progress, and leaderboards.
- Graphical pre-game launcher and in-game menu.
- Keyboard and mouse navigation in menus.
- Configurable Player 1 controls and controller assignment.
- Fullscreen toggle in Display settings (Windowed, Borderless, Exclusive).
- Save states and the runtime's state browser.
- NES-specific controller and branding artwork in the UI.
- Display settings: Window Scale (1-10), Integer Scale, Scaling Filter (Nearest/Linear/Sharp), V-Sync.
- Audio settings: Enable/Disable, Volume slider (0-100).
- Optional: Skip Launcher On Boot.

## Controls and settings

Use the keyboard or mouse to navigate menus. In menus, use the arrow keys to move, **Enter** to select, and **Escape** or **Backspace** to go back. While playing, press **Escape** to open the in-game menu.

Configure Player 1 controls and assign supported controllers under **Controls**. Toggle fullscreen under **Display** (Windowed, Borderless, Exclusive). Adjust **Window Scale** (1–10), **Integer Scale**, **Scaling Filter** (Nearest, Linear, Sharp), and **V-Sync**. Audio can be toggled with a **Volume** slider (0–100). Optionally enable **Skip Launcher On Boot** to launch directly into the game.

The game stores its configuration and save data in its managed game installation; use RecompLauncher to install and update the game.

## Downloading and building from source

There is currently **no release-tab build that you can download and install directly**. The player release is distributed through RecompLauncher. To build the project yourself, clone the repository with submodules and build it locally. This is a developer/source-build route, not a separate player installation method; use RecompLauncher to install and launch the game.

### Requirements

- Windows x64
- Visual Studio 2022 C++ Build Tools
- CMake 3.20 or newer
- Python 3.11 or newer
- The NESRecomp source checkout in the `nesrecomp` directory (git submodule)
- The Recomp Achievements SDK in `rl-achievements/sdk` (git submodule)
- Your own supported Super Mario Bros. 2 (USA, Rev 1) ROM

The ROM is an input to code generation and is not distributed by this project.

### Configure and build

Clone the repository with submodules, and put your supported ROM in the project root as `Super Mario Bros. 2 (USA) (Rev 1).nes`. From PowerShell in that directory, run:

```powershell
git clone --recurse-submodules https://github.com/tylep99/Super-Mario-Bros.-2-Recomp.git
cd Super-Mario-Bros.-2-Recomp
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

The game and launcher are built under `build\Release`. If your NESRecomp checkout or ROM is elsewhere, override `NESRECOMP_ROOT` or `NESRECOMP_ROM` at configure time.

The repository tracks some files under `build/`, including `build/smb2-seeds.txt`, which code generation reads. Do not delete or restore the whole `build/` directory from version control as a cleanup step. If CMake reports a cache path from another checkout, remove only the stale CMake cache data (`CMakeCache.txt` and `CMakeFiles`) in the affected build directory, then configure again from this project directory.
