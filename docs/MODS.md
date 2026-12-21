# Mods

Ghost Rider Recomp reads mods as **read-only folder overlays**. A mod never changes the files copied from your disc.

## Folder layout

Mods live in the data folder used by the recomp. Under RecompLauncher that folder is `{data}`; when you run the executable directly it is the folder next to `GhostRiderRecomp.exe` (or the folder passed with `--data`).

```
{data}/
  mods/
    HD Textures/
      mod.json          (optional)
      GR.ARC            replaces the disc's GR.ARC
      DATA/
        ...             replaces files under DATA/
```

Each direct subfolder of `mods/` is one mod. The mod's ID is its folder name. Files inside the mod folder replace disc files by their path from the disc root. Paths are case-insensitive on Windows.

Example `mod.json`:

```json
{
  "name": "HD Textures",
  "version": "1.0",
  "author": "Your Name",
  "description": "Replacement GR.ARC with higher resolution textures."
}
```

`name`, `version`, `author` and `description` are optional. Without `mod.json`, the folder name is used as the mod name.

## Enabling and disabling

- In the in-game launcher, open **Mods** (`F1`, `Esc` or the controller's Select/Share button). Each mod has an **ON / OFF** switch and the **Rescan mods folder** button reloads `mod.json` metadata and re-applies the overlay list.
- Enabled mod IDs are stored in `settings.ini` under `mods_enabled` as a comma-separated list.
- In RecompLauncher, the Mods tab uses `"mods": { "loader": "folder" }` from `recomplauncher.json` and the `{data}/mods` folder.

When a mod is disabled, the original disc file is used again on the next disc read.

## How lookup works

Disc (CD-ROM) reads are routed through the runtime VFS. Before opening a file from `{data}/game`, the VFS checks each enabled mod root in order and uses the first regular file that exists at the matching relative path. Writes, memory card files and IOP modules outside disc paths are not redirected.

## Limits

- Overlays are file-level. There is no archive packing or patch format; to change a file inside `GR.ARC`, supply a full replacement `GR.ARC`.
- There is no load-order editor; when two enabled mods contain the same file, the first enabled entry in `mods_enabled` wins.
- Mods must be legally redistributable by their authors. Do not put disc files or other copyrighted game data in a mod download.
- Mods copied from the disc root into `{data}/game` are not touched by the loader.
