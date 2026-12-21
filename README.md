# Ghost Rider Recomp

A clean-room native PC recompilation of **Ghost Rider** (PlayStation 2, NTSC-U, **SLUS-21306**) for Windows x64, with an in-game launcher, video and controller options, cheats, folder mods, RecompLauncher support and Recomp Achievements.

Built on the GPL-3.0 [ZarathosRecomp](https://github.com/johnatan28/ZarathosRecomp) project and [PS2Recomp](https://github.com/ran-j/PS2Recomp). IOP modules (sound, CD/DVD, pads) run through the included PS2Recomp IOP subsystem.

> **Clean-room notice:** this repository contains no game code, disc image, ELF, IOP modules, music, movies, textures or generated C++. You must supply your own legally dumped copy of Ghost Rider (USA). Setup copies its files from your disc image into your own data folder.

> **Current status:** the launcher, video modes, cheats, mods, achievements list and setup step are built and were checked, but emulation stops after the boot visuals in this build. Title, menus and gameplay are not reachable yet; see [Known limitations](#verification-status-and-known-limitations).

## Features

- **In-game launcher** (`F1`, `Esc` or controller Select/Share): Play, Video, Controls, Cheats, Mods, Upscalers, Achievements and About tabs. Opening it pauses emulation and blocks game input with a neutral pad state. Keyboard, mouse and controller navigation are supported.
- **Video up to 4K / 60 fps / 16:9**: window sizes from 1280x720 to 3840x2160 (windowed sizes larger than the desktop work area scale down to fit), fullscreen at the monitor's native resolution (`F11`), VSync, 30-144 fps host cap, 16:9 stretch (default, no black bars), 16:9 crop, original 4:3 and stretch-to-window, plus Nearest, Bilinear and Bicubic + RCAS spatial filters.
- **Controllers**: DualSense, Xbox and Switch Pro pads through raylib/GLFW gamepad mappings, with Xbox/DualSense or Nintendo face-button layout, stick deadzone, stick sensitivity and Y inversion. Keyboard fallback is always available.
- **Cheats menu**: twelve CodeBreaker (USA, SLUS-21306) cheats with live toggles. Six are instruction patches converted to runtime hooks in the locally generated C++; six write unlock/value flags into guest RAM each frame.
- **Mods**: folder-based, read-only overlays with live enable/disable and a folder rescan. See [docs/MODS.md](docs/MODS.md).
- **Achievements**: ten code-event achievements through the vendored Recomp Achievements SDK (`third_party/rl-achievements`) with casual marking when cheats are used. List: [achievements/ghost-rider.json](achievements/ghost-rider.json).
- **RecompLauncher**: format 1 manifest ([recomplauncher.json](recomplauncher.json)) with disc checks, a windowless `--prepare` setup step that extracts the player's own ISO, INI settings, saves and mods folder. See [docs/RECOMPLAUNCHER.md](docs/RECOMPLAUNCHER.md).

### FSR 4 and DLSS 5 status

**AMD FSR 4 and NVIDIA DLSS 5 are not active in this build.** The launcher and docs say so instead of showing fake switches.

- **FSR 4** needs AMD's FidelityFX SDK 2.4 signed DLLs and a Direct3D 12 or Vulkan present path with temporal inputs. This recomp presents a 2D OpenGL framebuffer through raylib. **Bicubic + RCAS** is a real built-in spatial filter derived from AMD FidelityFX FSR 1 and is labeled as such, not as FSR 4.
- **DLSS 5** is partner-only (no public SDK) and needs an NVIDIA RTX 50 GPU with D3D12/Vulkan. This release was built and tested on an AMD GPU.

Details and the path to real FSR 4: [docs/UPSCALERS.md](docs/UPSCALERS.md).

## Requirements

- Windows 10/11 x64.
- Your own dump of **Ghost Rider (USA)** for PS2, serial `SLUS-21306` (known Redump copy: 2,637,594,624 bytes, CRC32 `41798329`). The `.iso` format (2048-byte sectors) is supported by `--prepare`.
- Optional: a DualSense, Xbox or Switch Pro controller.
- Optional: [RecompLauncher](https://recomplauncher.com) for library integration, setup, cloud saves and online achievements.

## Quick start (release build)

1. Download `GhostRiderRecomp-v0.1.0-windows-x64.zip` from the Releases page and unpack it to a folder, for example `D:\Games\GhostRiderRecomp`.
2. Either add the folder to RecompLauncher as a local recomp and pick your Ghost Rider (USA) `.iso` on the setup screen, or run the setup step once by hand:

   ```bat
   GhostRiderRecomp.exe --prepare --game "D:\Dumps\Ghost Rider (USA).iso" --data "D:\Games\GhostRiderRecomp"
   ```

   This copies the disc files to `D:\Games\GhostRiderRecomp\game` and prints `progress` lines. It takes a minute or two for the 2.6 GB image and needs that much free disk space.
3. Start the game:

   ```bat
   GhostRiderRecomp.exe --game "D:\Games\GhostRiderRecomp\game\SLUS_213.06" --data "D:\Games\GhostRiderRecomp"
   ```

   Or simply run `GhostRiderRecomp.exe` from its folder when `game\SLUS_213.06` is next to it.
4. Press `F1`, `Esc` or controller Select to open the launcher. Pick resolution, 16:9, filter and controls, then press **Resume Game**.

Diagnostics: `GhostRiderRecomp.exe --self-test` runs the non-GUI checks (settings, cheats, mods, ISO extractor, upscaler detection). `--help` shows usage.

## In-game controls

### Launcher

| Input | Action |
| --- | --- |
| `F1`, `Esc`, pad Select/Share | Open / close launcher (pauses the game) |
| Mouse | Click tabs, switches, sliders, buttons |
| Arrow keys / `W` `A` `S` `D` / D-pad | Move focus; Left/Right change options |
| `Enter` / `Space` / pad bottom face button | Toggle switch or press button |
| `Q` / `E` or pad LB / RB | Previous / next tab |
| `Backspace` / pad right face button | Close launcher |
| `F11` | Toggle fullscreen while playing (while the launcher is open, use the Fullscreen switch in the Video tab) |
| `F12` | Save a screenshot to `{data}/screenshots/` while playing (3840x2160 on a 4K fullscreen, 1920x1080 at 1080p) |

### Game pad (PS2 mapping)

Left stick / D-pad move, Cross attack, Circle jump, Square grapple, Triangle interaction, L1/R1/L2/R2 attacks and dodge, L3/R3 lock-on and camera, Start pause. Keyboard fallback: arrows/WASD, `X`/`Space` Cross, `C` Circle, `Z` Square, `V` Triangle, `Q`/`E` L1/L2, `Left Shift`/`Right Shift` L2/R2, `Enter` Start, `Tab` Select.

## Cheats

Cheats are from the CodeBreaker USA (SLUS-21306) list. Instruction cheats live in hooks inserted into the locally generated C++ by `tools/apply_cheat_hooks.py`; the hooks check atomic switches in `runtime/src/ghostrider_cheats.*`. Unlock cheats write the game's flag words into guest RAM every frame.

| Cheat | Type | Effect |
| --- | --- | --- |
| Infinite Health | Hook | Health stays at maximum |
| Infinite Spirit | Hook | Spirit does not drain |
| Max Link Charge | Hook | Link Charge stays full |
| Infinite Souls Usage | Hook | Souls are not spent |
| Extra Souls | Hook | Souls gain uses zero instead of negating |
| Quick Max Souls | Hook | Soul gain branch always runs |
| Unlock All Cheats | RAM | `0x006BD890 = 1` |
| Unlock All Comics | RAM | Nine comic flags |
| Unlock All Movies | RAM | Four movie flags |
| Unlock All Gallery | RAM | Five gallery flags |
| Max Specials | RAM | Bike, Shotgun, Link, Spirit and Health specials |
| Max New Moves | RAM | Light, Heavy and Fire move ranks |

Using any cheat marks the rest of the RecompLauncher achievement session as casual.

## Achievements

| Event | Title | Trigger |
| --- | --- | --- |
| `first_ride` | First Ride | Enter gameplay with a valid health value |
| `hells_edge` | Hell's Edge | Health is at 15% or less |
| `spirit_full` | Spirit Full | Spirit gauge reaches 100% |
| `link_full` | Full Link | Link Charge reaches 100% |
| `cheat_master` | Cheat Master | In-game cheat unlock flag is set |
| `comics_complete` | Cover Collector | All comic flags set |
| `movies_complete` | Midnight Movies | All movie flags set |
| `gallery_complete` | Gallery Master | All gallery flags set |
| `specials_max` | Specialist | All five specials maxed |
| `moves_max` | Move Master | All three move categories maxed |

Online unlock sync needs RecompLauncher (it starts the game with `RL_SESSION`). Without it the SDK is a no-op and the in-game launcher shows Offline. Uploading the achievements list to RecompLauncher's service needs the project owner's developer account; the steps are in [docs/RECOMPLAUNCHER.md](docs/RECOMPLAUNCHER.md).

## Mods

Put each mod in its own folder under `{data}/mods/<mod id>/`. Files inside replace disc files by path (`GR.ARC`, `DATA/...`). An optional `mod.json` gives `name`, `version`, `author` and `description`. Toggle mods in the Mods tab or with RecompLauncher's Mods tab. Full details: [docs/MODS.md](docs/MODS.md).

## Building from source

Prerequisites: Visual Studio 2022 with the C++ workload, CMake 3.21+, Git, Python 3, and a Ghost Rider (USA) disc image.

The helper script automates the steps below:

```powershell
# Clone and build PS2Recomp at the pinned commit, apply patches/ps2recomp-ghostrider.patch,
# run PS2Recomp, add cheat hooks, then build build/Release/GhostRiderRecomp.exe.
powershell -ExecutionPolicy Bypass -File scripts/build_windows.ps1

# Optimized build of the generated code (slow compile, use for a release executable):
powershell -ExecutionPolicy Bypass -File scripts/build_windows.ps1 -SkipRecomp -Optimized
```

Manual equivalent:

1. Extract your disc files to `game/` with `python tools/disc_tool.py "Ghost Rider (USA).iso" --extract-all game` (requires `game/SLUS_213.06`).
2. Clone PS2Recomp into `tools/PS2Recomp`, check out commit `5f8756a3235ad42240f96558f4bbf2a44e8b9997`, apply `patches/ps2recomp-ghostrider.patch`, and build Release: `cmake -S tools/PS2Recomp -B tools/PS2Recomp/b` then `cmake --build tools/PS2Recomp/b --config Release --parallel`.
3. Generate the C++: `tools/PS2Recomp/b/ps2xRecomp/Release/ps2_recomp.exe re/ghostrider.toml` (writes 11,313 files to `generated/`).
4. Add cheat hooks: `python tools/apply_cheat_hooks.py` (idempotent; patches five generated files).
5. Configure and build: `cmake -S . -B build -DGHOSTCOMP_FAST_ITERATION=ON` then `cmake --build build --config Release --parallel`. Use `-DGHOSTCOMP_FAST_ITERATION=OFF` for an optimized build of generated functions.

The PS2Recomp patch adds: `VideoOptions` (window size, fullscreen, vsync, fps cap, aspect modes, scaler, sharpness), deferred window apply, emulation pause, a bicubic + RCAS presentation path, VFS overlay roots, and configurable pad backend. Apply it with `git apply` inside a PS2Recomp checkout.

Build outputs and tool caches (`build/`, `generated/`, `game/`, `tools/PS2Recomp/`, `.upstream/`) are ignored by git and must never be committed.

## Repository layout

| Path | Contents |
| --- | --- |
| `runtime/src/` | Runtime integration: launcher UI, config, mods, cheats, achievements, ISO extractor, self-test, overrides, main. |
| `re/` | PS2Recomp configuration for this ELF and RE helper resources. |
| `tools/apply_cheat_hooks.py` | Idempotent post-recomp script that inserts cheat hooks into generated C++. |
| `tools/disc_tool.py` | Clean-room helper to inspect and extract your own PS2 disc image. |
| `patches/ps2recomp-ghostrider.patch` | Runtime changes needed in PS2Recomp (7 files). |
| `achievements/ghost-rider.json` | Recomp Achievements events list. |
| `docs/` | Mods, upscalers, RecompLauncher/achievements notes. |
| `scripts/` | Windows build and release packaging scripts. |

## Verification status and known limitations

- **The game stops after its boot sequence in this build.** The recomp draws 128 frames of boot visuals (colored loading shapes) at 60 guest fps and 60 host fps. After that, EE thread 1 hits `pc=0` from `branch_pc=0x2f3e8c` and exits; `activeThreads=3`, `pc=0x0`. The window keeps showing the last frame and the launcher still opens, but title, menus and gameplay are not reachable. The unmodified upstream checkout built on the same machine stalls at the same point with the same 128 frame uploads, so this is an upstream bring-up problem and not caused by the launcher, cheats, mods or upscaler changes. A full playthrough was not possible.
- **What was checked:** `--self-test` passes all 29 checks (settings, cheats, mods, ISO extractor, upscaler status). `--prepare` extracts a real disc image and reports progress. The in-game launcher was opened and clicked through with real key and mouse input at 1080p and 4K: tabs, video switches, cheats, mods rescan/toggle, upscaler status, achievements list, pause/resume, `F11` fullscreen at 3840x2160 (60 guest fps / 60 host fps), return to a 1920x1080 window, and `F12` screenshots written to `{data}/screenshots/` at 3840x2160 (4K fullscreen) and 1920x1080 (1080p window). Changing VSync (off and on again) and the upscaler filter while fullscreen kept the window at 3840x2160 for the whole check (window rectangle polled every 3 ms for 8.5 s). An Xbox controller was detected by the gamepad backend; DualSense, Switch Pro and an actual gameplay session were not tested.
- **FSR 4 and DLSS 5 are not available** in this build (see above). 4K output uses the original 640x448 framebuffer upscaled with Bicubic + RCAS; it is not native 4K internal rendering.
- **Windowed and fullscreen sizes:** windowed sizes larger than the desktop work area scale down to fit, so 3840x2160 windowed on a 3840x2160 display becomes 3598x2024. Fullscreen switches to the monitor's native resolution, which gives 3840x2160 on a 4K display.
- **Fullscreen color on HDR displays:** the build machine has Windows HDR (Advanced Color) enabled on its 4K display. 4K fullscreen filled the screen at 60 fps, but fullscreen captures there looked darker and more saturated than windowed mode. Windowed mode matched the saved framebuffer colors. The OpenGL present path outputs SDR; if fullscreen looks too dark on your HDR display, turn HDR off for the display or use a windowed size.
- **Release binary build mode:** the `v0.1.0` release zip contains the fast-iteration executable (`GHOSTCOMP_FAST_ITERATION=ON`, an unoptimized `/Od` build of about 375 MB) that was used during bring-up. It held 60 fps in the boot frame at 4K. To get an optimized executable, rebuild with `powershell -ExecutionPolicy Bypass -File scripts/build_windows.ps1 -SkipRecomp -Optimized`.
- Windows x64 only. No Linux/macOS binaries are provided; the code is portable C++ plus PS2Recomp, but only Windows is built.
- Setup supports `.iso` (2048-byte sectors) disc images only, not `.bin/.cue` or compressed formats.
- Mods are file-level overlays without archive patching or load-order UI. Enabling a mod and listing it work; in-game effect could not be observed because the game does not reach disc-heavy gameplay.
- RecompLauncher store listing and service-side achievements upload need the owner's developer account (steps in `docs/RECOMPLAUNCHER.md`).
- Online achievement sync was not tested against the live RecompLauncher service from this build machine; the SDK compiles, initializes, and is a no-op when no `RL_SESSION` is present. No achievement can fire in gameplay until the boot stall is fixed.

## Credits and license

- **License:** GPL-3.0 (see `LICENSE`).
- **Based on:** [ZarathosRecomp](https://github.com/johnatan28/ZarathosRecomp) and [PS2Recomp](https://github.com/ran-j/PS2Recomp) (GPL-3.0).
- **Libraries:** raylib (zlib), GLFW (zlib), FFmpeg (LGPL/GPL per build), Recomp Achievements SDK and rcheevos (MIT), cJSON (MIT).
- **Bicubic + RCAS:** RCAS algorithm derived from AMD FidelityFX FSR 1 (`ffx_fsr1.h`, MIT).
- **Cheat codes:** community CodeBreaker USA (SLUS-21306) codes.
- Ghost Rider is a trademark of its respective owners. This is an unofficial fan project with no affiliation with or endorsement by the rights holders.
