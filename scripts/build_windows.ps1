param(
    [switch]$SkipRecomp,
    [switch]$Optimized
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$ps2recomp = "tools/PS2Recomp"
$pinnedCommit = "5f8756a3235ad42240f96558f4bbf2a44e8b9997"

if (!(Test-Path $ps2recomp)) {
    Write-Host "Cloning PS2Recomp at pinned commit $pinnedCommit ..."
    git clone https://github.com/ran-j/PS2Recomp.git $ps2recomp
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    git -C $ps2recomp checkout $pinnedCommit
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    git -C $ps2recomp apply (Join-Path $root "patches/ps2recomp-ghostrider.patch")
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
} elseif (!(Select-String -Path "$ps2recomp/ps2xRuntime/include/ps2_runtime.h" -Pattern "isEmulationPaused" -Quiet)) {
    Write-Host "Applying patches/ps2recomp-ghostrider.patch ..."
    git -C $ps2recomp apply (Join-Path $root "patches/ps2recomp-ghostrider.patch")
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$runtimeLib = "$ps2recomp/b/ps2xRuntime/Release/ps2_runtime.lib"
if (!(Test-Path $runtimeLib)) {
    Write-Host "Building PS2Recomp Release libraries ..."
    cmake -S $ps2recomp -B "$ps2recomp/b"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    cmake --build "$ps2recomp/b" --config Release --parallel
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

if (!(Test-Path "game/SLUS_213.06")) {
    throw "game/SLUS_213.06 is missing. Extract your own Ghost Rider (USA) disc first, for example: python tools/disc_tool.py `"Ghost Rider (USA).iso`" --extract-all game"
}

$recompiler = "$ps2recomp/b/ps2xRecomp/Release/ps2_recomp.exe"
if (!$SkipRecomp -or !(Test-Path "generated/register_functions.cpp")) {
    if (!(Test-Path $recompiler)) { throw "Recompiler not found: $recompiler" }
    Write-Host "Generating C++ with PS2Recomp ..."
    & $recompiler "re/ghostrider.toml"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    Write-Host "Adding runtime cheat hooks to generated C++ ..."
    python tools/apply_cheat_hooks.py
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$fast = if ($Optimized) { "OFF" } else { "ON" }
Write-Host "Configuring Ghost Rider Recomp (GHOSTCOMP_FAST_ITERATION=$fast) ..."
cmake -S . -B build -DGHOSTCOMP_FAST_ITERATION=$fast
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Host "Building Release executable ..."
cmake --build build --config Release --target ghostcomp --parallel
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "Built: build/Release/GhostRiderRecomp.exe"
