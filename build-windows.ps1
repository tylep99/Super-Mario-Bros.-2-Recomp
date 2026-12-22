#!/usr/bin/env pwsh
<#
.SYNOPSIS
    Build and package Super Mario Bros. 2 (USA) Recomp for Windows.
.DESCRIPTION
    Builds the release profile with MSVC (default) or MinGW, then packages the
    runtime folder (executable, SDL2, assets, mods runtime, recomplauncher.json)
    into a portable ZIP.
.PARAMETER Rom
    Path to the Super Mario Bros. 2 (USA) (Rev 1).nes ROM.
.PARAMETER Version
    Version string for the package (e.g. "0.5.0").
.PARAMETER Toolchain
    "MSVC" (default, Visual Studio 2022) or "MinGW".
.PARAMETER NoPackage
    Build only; do not create the portable ZIP.
.PARAMETER OutDir
    Output directory for the ZIP (default: release-windows).
#>

param(
    [Parameter(Mandatory=$true)]
    [string]$Rom,

    [Parameter(Mandatory=$true)]
    [string]$Version,

    [ValidateSet("MSVC", "MinGW")]
    [string]$Toolchain = "MSVC",

    [switch]$NoPackage,

    [string]$OutDir = "release-windows"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$Repo = $PSScriptRoot
$Target = "SMB2USA-native"
$ReleaseSlug = "smb2-usa-rev1"
$BuildDir = if ($Toolchain -eq "MSVC") { Join-Path $Repo "build" } else { Join-Path $Repo "build-mingw" }

# Release builds must be clean; remove any cached generator mismatch.
if (Test-Path $BuildDir) { Remove-Item $BuildDir -Recurse -Force }

Write-Host "==================== Super Mario Bros. 2 (Windows $Toolchain) ===================="

# Configure
$configureArgs = @(
    "-S", $Repo
    "-B", $BuildDir
    "-DNESRECOMP_BUILD_PROFILE=release"
    "-DNESRECOMP_ROM=$Rom"
)
if ($Toolchain -eq "MSVC") {
    $configureArgs += "-G", "Visual Studio 17 2022", "-A", "x64"
} else {
    $configureArgs += "-G", "MinGW Makefiles", "-DCMAKE_BUILD_TYPE=Release"
}

& cmake @configureArgs
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed." }

# Build
& cmake --build $BuildDir --config Release --parallel 4
if ($LASTEXITCODE -ne 0) { throw "CMake build failed." }

# Locate the executable
$Bin = Get-ChildItem -Recurse -Depth 3 -File -Path $BuildDir |
    Where-Object { $_.Name -eq "$Target.exe" } |
    Select-Object -First 1
if (-not $Bin) { throw "ERROR: no '$Target.exe' under $BuildDir" }
$BinDir = $Bin.DirectoryName
Write-Host "      EXE: $($Bin.FullName) $(('{0:N1} MB' -f ($Bin.Length/1MB)))"

if ($NoPackage) {
    Write-Host "      (NoPackage) done."
    exit 0
}

# Stage the portable package: everything beside the exe plus the launcher manifest.
$portableDir = Join-Path $OutDir "Super Mario Bros. 2 Recomp"
$portableZip = Join-Path $OutDir "$ReleaseSlug-windows-$Version-x64.zip"
if (Test-Path $portableDir) { Remove-Item $portableDir -Recurse -Force }
New-Item -ItemType Directory -Path $portableDir -Force | Out-Null
Copy-Item (Join-Path $BinDir '*') $portableDir -Recurse -Force
Copy-Item (Join-Path $Repo 'recomplauncher.json') (Join-Path $portableDir 'recomplauncher.json') -Force
if (Test-Path $portableZip) { Remove-Item $portableZip -Force }
Compress-Archive -Path (Join-Path $portableDir '*') -DestinationPath $portableZip -CompressionLevel Optimal
if (-not (Test-Path $portableZip)) { throw 'Portable archive was not created.' }

Write-Host "      BUILT: $portableZip"
