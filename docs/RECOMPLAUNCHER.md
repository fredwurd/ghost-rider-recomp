# RecompLauncher, releases and achievements

This repository is prepared for RecompLauncher: it contains `recomplauncher.json` (valid against the RecompLauncher format 1 schema), an achievements event list, and a release layout that the launcher can install as a portable folder or zip.

## Files in this repository

| File | Purpose |
| --- | --- |
| `recomplauncher.json` | Format 1 manifest: game input, setup step, start command, INI config, settings, saves, mods folder, actions. |
| `achievements/ghost-rider.json` | Recomp Achievements events list (format 1, console `ps2`, game `ghostriderrecomp`, 10 events). |
| `runtime/src/ghostrider_achievements.cpp` | Fires the same event names and calls `rl_ach_casual("cheats")` when cheats are active. |
| `third_party/rl-achievements/` | Vendored Recomp Achievements SDK (C library) and its license. |
| `scripts/make_release.ps1` | Builds the release zip with the manifest at the zip top, as RecompLauncher expects. |

## How the manifest works

- **Input `game`**: accepts your own Ghost Rider (USA) `.iso`. The launcher checks that the top folder contains `SLUS_213.06` and that the disc serial is `SLUS-21306`. Known Redump hash: size `2637594624`, CRC32 `41798329` ("Ghost Rider (USA)").
- **Setup (`prepare`)**: runs `GhostRiderRecomp.exe --prepare --game={input:game} --data {data}` with no window. The executable reads the ISO9660 image, copies every file to `{data}/game`, prints `progress` lines, refuses wrong discs with `wrong-input game <reason>`, and writes `{data}/game/.ghostrider-prepared` last. The done files are `SLUS_213.06`, `GR.ARC` and the marker. After setup, the disc image is not needed to play.
- **Start**: runs `GhostRiderRecomp.exe --game={data}/game/SLUS_213.06 --data {data}`.
- **Config**: INI file `{data}/settings.ini`. The same keys are used by the in-game launcher and by RecompLauncher settings rows (video, controller, cheats).
- **Mods**: `{data}/mods`, loader `folder` (see `docs/MODS.md`).
- **Saves**: `{data}/game/mc0.ps2`.

## Achievements

The 10 achievements use code events fired by the recomp (`source: "events"`):

| ID | Event | Title | Points |
| --- | --- | --- | --- |
| 1 | `first_ride` | First Ride | 5 |
| 2 | `hells_edge` | Hell's Edge | 10 |
| 3 | `spirit_full` | Spirit Full | 10 |
| 4 | `link_full` | Full Link | 10 |
| 5 | `cheat_master` | Cheat Master | 25 |
| 6 | `comics_complete` | Cover Collector | 10 |
| 7 | `movies_complete` | Midnight Movies | 10 |
| 8 | `gallery_complete` | Gallery Master | 10 |
| 9 | `specials_max` | Specialist | 25 |
| 10 | `moves_max` | Move Master | 50 |

When launched from RecompLauncher, the launcher sets `RL_SESSION`; the SDK connects over that pipe, sends `event` messages, and shows unlocks. When launched outside RecompLauncher, the SDK calls do nothing and the in-game launcher shows "Offline". The in-game Achievements tab also shows which events fired in the current session.

Using any cheat marks the rest of the session as casual (`rl_ach_casual("cheats")`), which matches the Recomp Achievements rule for cheat menus. The event list has **not** been uploaded to the RecompLauncher service from here, because that needs the project owner's developer account.

For a local SDK check, the SDK's test mode can load a list with `RL_ACH_TEST` (see `third_party/rl-achievements/README.md`).

## Publishing on RecompLauncher

These steps need the project owner's account; they were not performed automatically from this build machine.

1. Push this repository to GitHub (`fredwurd/ghost-rider-recomp`).
2. Create a release (for example tag `v0.1.0`) and upload `dist/GhostRiderRecomp-v0.1.0-windows-x64.zip`. The zip has `recomplauncher.json`, `GhostRiderRecomp.exe`, the runtime DLLs, README and license at its top level. Never add the ISO, `game/` files or generated C++.
3. Claim the recomp in the RecompLauncher developer hub (`https://recompstore.com/hub`, linked from RecompLauncher's developer docs) using the GitHub repository. That gives the project its page and an Achievements editor under PC recomps.
4. Paste `achievements/ghost-rider.json` into the developer hub's Achievements editor and submit it for review. Event names must match the table above.
5. Submit the store page for listing (developer hub / `https://recomplauncher.com/submit?platform=pc`), point it at the GitHub release, and fill in the support/known-limitations text: the current release stops after the boot visuals and does not reach title or gameplay yet (upstream bring-up problem, see the README), and full AMD FSR 4 and NVIDIA DLSS 5 are not active in the current OpenGL build. Do not mark the listing as fully playable until the boot stall is fixed.

No credentials for RecompLauncher or the developer hub are stored in this repository.
