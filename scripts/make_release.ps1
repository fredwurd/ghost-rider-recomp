param(
    [string]$Version = "0.1.0"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$exe = "build/Release/GhostRiderRecomp.exe"
if (!(Test-Path $exe)) { throw "Missing $exe. Build first with scripts/build_windows.ps1." }
if (!(Test-Path "recomplauncher.json")) { throw "Missing recomplauncher.json." }

$name = "GhostRiderRecomp-v$Version-windows-x64"
$stage = Join-Path $env:TEMP $name
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory -Path $stage | Out-Null

Copy-Item $exe $stage
Get-ChildItem "build/Release/*.dll" -ErrorAction SilentlyContinue | Copy-Item -Destination $stage
Copy-Item "recomplauncher.json" $stage
Copy-Item "README.md" $stage
Copy-Item "LICENSE" $stage
Copy-Item -Recurse "docs" (Join-Path $stage "docs")
New-Item -ItemType Directory -Path (Join-Path $stage "achievements") | Out-Null
Copy-Item "achievements/ghost-rider.json" (Join-Path $stage "achievements/ghost-rider.json")

# Clean-room guard: never include game data, disc images, generated C++ or build folders.
$forbidden = Get-ChildItem $stage -Recurse -File | Where-Object {
    $_.Extension -in @(".iso", ".elf", ".irx") -or $_.Name -in @("SLUS_213.06", "GR.ARC", "SYSTEM.CNF")
}
if ($forbidden) {
    throw "Refusing to package forbidden game files: $($forbidden.FullName -join ', ')"
}

$dist = Join-Path $root "dist"
New-Item -ItemType Directory -Path $dist -Force | Out-Null
$zip = Join-Path $dist "$name.zip"
if (Test-Path $zip) { Remove-Item -Force $zip }
Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zip -Force
Remove-Item -Recurse -Force $stage

$hash = Get-FileHash -Algorithm SHA256 $zip
Write-Host "Release zip: $zip"
Write-Host "Size: $([math]::Round((Get-Item $zip).Length / 1MB, 1)) MB"
Write-Host "SHA-256: $($hash.Hash)"
