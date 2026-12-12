$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
cmake -S $root -B (Join-Path $root 'build') -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build (Join-Path $root 'build') --config Release --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake -S (Join-Path $root 'installer') -B (Join-Path $root 'build\setup') -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build (Join-Path $root 'build\setup') --config Release --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Copy-Item (Join-Path $root 'recomplauncher.json') (Join-Path $root 'build\Release\recomplauncher.json') -Force

$portableDir = Join-Path $root 'build\portable\Super Mario Bros. 2 Recomp'
$portableZip = Join-Path $root 'build\Super-Mario-Bros-2-Recomp-v0.1.4-windows-x64.zip'
if (Test-Path $portableDir) { Remove-Item $portableDir -Recurse -Force }
New-Item -ItemType Directory -Path $portableDir -Force | Out-Null
Copy-Item (Join-Path $root 'build\Release\*') $portableDir -Recurse -Force
if (Test-Path $portableZip) { Remove-Item $portableZip -Force }
Compress-Archive -Path (Join-Path $portableDir '*') -DestinationPath $portableZip -CompressionLevel Optimal
if (-not (Test-Path $portableZip)) { throw 'Portable release archive was not created.' }
exit 0
