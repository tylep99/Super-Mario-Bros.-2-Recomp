#!/usr/bin/env bash
# Linux AppImage build wrapper for Super Mario Bros. 2 (USA) Recomp
# Usage: ./build-linux.sh --rom <path> --version <X.Y.Z> [--no-package] [--config prod|debug]

set -euo pipefail

# Engine location (submodule)
export NES_ENGINE="$(cd "$(dirname "${BASH_SOURCE[0]}")/nesrecomp" && pwd)"

# Project root
export REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# Title metadata
export APP_NAME="Super Mario Bros. 2"
export CMAKE_TARGET="SMB2USA-native"
export RELEASE_SLUG="smb2-usa-rev1"
export ROM_EXTS="nes"

# Optional: extra args passed to the executable
export EXTRA_ARGS=""

# Optional hooks (empty by default)
export PREBUILD_CMD=""
export POSTBUILD_CMD=""
export REGEN_CMD=""

# Called by the engine's packaging step with the AppImage payload directory, so
# the RecompLauncher manifest ships beside the executable as it does on Windows.
nes_platform_stage() {
    local payload="$1"
    cp "$REPO/recomplauncher.json" "$payload/recomplauncher.json"
    echo "      staged recomplauncher.json"
}

# Source the engine's shared build script
source "$NES_ENGINE/tools/build_cycle_linux.sh"