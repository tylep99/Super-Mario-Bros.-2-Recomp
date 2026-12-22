#!/usr/bin/env pwsh
<#
.SYNOPSIS
    Build and package Super Mario Bros. 2 (USA) Recomp for Windows
.DESCRIPTION
    Builds the release profile and packages a portable ZIP using the engine's package_cycle_windows.ps1
.PARAMETER Rom
    Path to the Super Mario Bros. 2 (USA) (Rev 1).nes ROM
.PARAMETER Version
    Version string for the package (e.g., "0.3.5")
.PARAMETER Toolchain
    Build toolchain: "MinGW" (default) or "MSVC"
.PARAMETER NoPackage
    Build without packaging (quick local build)
.PARAMETER OutDir
    Output directory for the package (default: release-windows)
#>

param(
    [Parameter(Mandatory=$true)]
    [string]$Rom,

    [Parameter(Mandatory=$true)]
    [string]$Version,

    [ValidateSet("MinGW", "MSVC")]
    [string]$Toolchain = "MinGW",

    [switch]$NoPackage,

    [string]$OutDir = "release-windows"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$Engine = Join-Path $PSScriptRoot "nesrecomp"
$Repo = $PSScriptRoot
$AppName = "Super Mario Bros. 2"
$Target = "SMB2USA-native"
$ReleaseSlug = "smb2-usa-rev1"
$RomExts = "nes"

# Set up environment for the engine's packaging script
$env:NES_ENGINE = $Engine
$env:REPO = $Repo
$env:APP_NAME = $AppName
$env:CMAKE_TARGET = $Target
$env:RELEASE_SLUG = $ReleaseSlug
$env:ROM_EXTS = $RomExts

# Build configuration
$Config = "Release"
$BuildDir = if ($Toolchain -eq "MSVC") { "$Repo/build" } else { "$Repo/build-mingw" }
$CMakeArgs = @(
    "-S", $Repo
    "-B", $BuildDir
    "-DCMAKE_BUILD_TYPE=Release"
    "-DNESRECOMP_BUILD_PROFILE=release"
    "-DNESRECOMP_ROM=$Rom"
)

if ($Toolchain -eq "MinGW") {
    $CMakeArgs += "-G", "MinGW Makefiles"
    $env:CC = "x86_64-w64-mingw32-gcc"
    $env:CXX = "x86_64-w64-mingw32-g++"
}

Write-Host "==================== $AppName (Windows $Toolchain) ===================="

# Configure and build
& python3 "$Engine/tools/build_record.py" prepare --build $BuildDir
cmake @CMakeArgs
cmake --build $BuildDir --config Release --parallel 4

# Locate the built executable
$Bin = Get-ChildItem -Recurse -Depth 3 -File -Path $BuildDir |
    Where-Object { $_.Name -eq "$Target.exe" -and (file $_.FullName | Select-String "PE32") } |
    Select-Object -First 1
if (-not $Bin) { throw "ERROR: no PE32 executable named '$Target.exe' under $BuildDir" }
Write-Host "      ELF: $($Bin.FullName) $(('{0:N1} MB' -f ($Bin.Length/1MB)))"

if ($NoPackage) {
    Write-Host "      (--no-package) done."
    exit 0
}

# Package using engine script
$PackageArgs = @(
    "-ProjectRoot", $Repo
    "-Target", $Target
    "-Title", $AppName
    "-Rom", $Rom
    "-Version", $Version
    "-OutDir", $OutDir
)

if ($Toolchain -eq "MSVC") {
    $PackageArgs += "-Toolchain", "MSVC"
}

Write-Host "Packaging..."
& "$Engine/tools/package_cycle_windows.ps1" @PackageArgs

Write-Host "Done. Output in $OutDir/"