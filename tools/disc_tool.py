#!/usr/bin/env python3
"""Clean-room PlayStation 2 ISO 9660 helper for Ghost Rider (USA).

Reads only the player's own disc image. Never bundles game data.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import stat
import sys
import zlib
from dataclasses import dataclass, field
from pathlib import Path

SECTOR = 2048
DESIRED_FILES = (
    "SYSTEM.CNF",
    "SLUS_213.06",
)


def le32(data: bytes, offset: int) -> int:
    return int.from_bytes(data[offset : offset + 4], "little")


def be32(data: bytes, offset: int) -> int:
    return int.from_bytes(data[offset : offset + 4], "big")


@dataclass
class Entry:
    name: str
    path: str
    lba: int
    size: int
    is_dir: bool
    extents: list[tuple[int, int]] = field(default_factory=list)


class Iso9660:
    def __init__(self, path: Path) -> None:
        self.path = path
        self.file_size = path.stat().st_size
        self.fp = path.open("rb")
        pvd = self._sector(16)
        if pvd[1:6] != b"CD001":
            raise ValueError("Not an ISO 9660 image (missing CD001 volume descriptor).")
        self.block_size = int.from_bytes(pvd[128:130], "little")
        if self.block_size != SECTOR:
            raise ValueError(f"Unsupported logical block size {self.block_size}.")
        self.volume_sectors = le32(pvd, 80)
        self.volume_id = pvd[40:72].decode("ascii", "replace").strip()
        self.root = self._parse_record(pvd[156:], "")
        if not self.root.is_dir:
            raise ValueError("Invalid root directory record.")

    def _sector(self, lba: int) -> bytes:
        self.fp.seek(lba * SECTOR)
        data = self.fp.read(SECTOR)
        if len(data) < SECTOR:
            raise ValueError(f"Truncated image at sector {lba}.")
        return data

    def _read_range(self, lba: int, size: int) -> bytes:
        self.fp.seek(lba * self.block_size)
        return self.fp.read(size)

    def _parse_record(self, rec: bytes, parent: str) -> Entry:
        length = rec[0]
        if length < 34:
            raise ValueError("Invalid directory record.")
        lba = le32(rec, 2)
        size = le32(rec, 10)
        flags = rec[25]
        name_len = rec[32]
        raw_name = rec[33 : 33 + name_len]
        if raw_name == b"\x00":
            name = "."
        elif raw_name == b"\x01":
            name = ".."
        else:
            name = raw_name.decode("ascii", "replace")
            if ";" in name:
                name = name.split(";", 1)[0]
            name = name.rstrip(".")
        is_dir = bool(flags & 0x02)
        path = name if parent in ("", ".") else f"{parent}/{name}"
        return Entry(name, path, lba, size, is_dir, [(lba, size)])

    def entries(self, directory: Entry | None = None) -> list[Entry]:
        directory = directory or self.root
        data = self._read_range(directory.lba, directory.size)
        result: list[Entry] = []
        pos = 0
        while pos < len(data):
            length = data[pos]
            if length == 0:
                pos = (pos // SECTOR + 1) * SECTOR
                continue
            rec = data[pos : pos + length]
            entry = self._parse_record(rec, directory.path)
            entry.extents = []
            multiple = bool(rec[25] & 0x80)
            entry.extents.append((entry.lba, entry.size))
            pos += length
            if multiple:
                # Join extra extents carrying the same identifier.
                while pos < len(data):
                    nxt_len = data[pos]
                    if nxt_len == 0:
                        pos = (pos // SECTOR + 1) * SECTOR
                        continue
                    nxt = data[pos : pos + nxt_len]
                    if nxt[33 : 33 + nxt[32]] != rec[33 : 33 + rec[32]]:
                        break
                    entry.extents.append((le32(nxt, 2), le32(nxt, 10)))
                    entry.size += le32(nxt, 10)
                    more = bool(nxt[25] & 0x80)
                    pos += nxt_len
                    if not more:
                        break
            if entry.name not in (".", ".."):
                result.append(entry)
        return result

    def walk(self, directory: Entry | None = None):
        directory = directory or self.root
        for entry in self.entries(directory):
            yield entry
            if entry.is_dir:
                yield from self.walk(entry)

    def find(self, wanted: str) -> Entry:
        clean = wanted.replace("\\", "/").strip("/").upper()
        for entry in self.walk():
            if entry.path.upper() == clean:
                return entry
        raise FileNotFoundError(wanted)

    def extract(self, entry: Entry, destination: Path) -> None:
        if entry.is_dir:
            destination.mkdir(parents=True, exist_ok=True)
            return
        destination.parent.mkdir(parents=True, exist_ok=True)
        with destination.open("wb") as out:
            for lba, size in entry.extents:
                self.fp.seek(lba * self.block_size)
                remaining = size
                while remaining:
                    chunk = self.fp.read(min(remaining, 4 * 1024 * 1024))
                    if not chunk:
                        raise ValueError(f"Truncated extent for {entry.path}.")
                    out.write(chunk)
                    remaining -= len(chunk)

    def read(self, entry: Entry) -> bytes:
        chunks = []
        for lba, size in entry.extents:
            self.fp.seek(lba * self.block_size)
            chunks.append(self.fp.read(size))
        return b"".join(chunks)

    def close(self) -> None:
        self.fp.close()


def file_hashes(path: Path) -> dict:
    crc = 0
    sha = hashlib.sha256()
    md5 = hashlib.md5()
    with path.open("rb") as fp:
        while True:
            chunk = fp.read(8 * 1024 * 1024)
            if not chunk:
                break
            crc = zlib.crc32(chunk, crc)
            sha.update(chunk)
            md5.update(chunk)
    return {"size": path.stat().st_size, "crc32": f"{crc & 0xFFFFFFFF:08x}", "md5": md5.hexdigest(), "sha256": sha.hexdigest()}


def system_cnf_info(iso: Iso9660) -> dict:
    cnf = iso.read(iso.find("SYSTEM.CNF")).decode("ascii", "replace")
    info = {"raw": cnf.strip()}
    for line in cnf.splitlines():
        if "=" in line:
            key, value = line.split("=", 1)
            info[key.strip()] = value.strip()
    return info


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", type=Path, nargs="?", default=Path("Ghost Rider (USA).iso"))
    parser.add_argument("--list", action="store_true", help="List every file on the disc.")
    parser.add_argument("--info", action="store_true", help="Show volume, serial and whole-image hashes.")
    parser.add_argument("--extract", metavar="DISC_PATH", help="Extract one file or folder.")
    parser.add_argument("--out", type=Path, help="Output file or folder for --extract.")
    parser.add_argument("--extract-all", type=Path, help="Extract the full disc tree to this folder.")
    parser.add_argument("--extract-core", type=Path, help="Extract system files, ELF and IRX modules only.")
    args = parser.parse_args()

    if not args.iso.is_file():
        print(f"Disc image not found: {args.iso}", file=sys.stderr)
        return 2

    iso = Iso9660(args.iso)
    try:
        if args.info:
            cnf = system_cnf_info(iso)
            print(f"Volume: {iso.volume_id}")
            print(f"Image: {args.iso} | {iso.file_size} bytes | {iso.volume_sectors} sectors")
            print(f"BOOT2: {cnf.get('BOOT2', '?')} | VER: {cnf.get('VER', '?')} | VMODE: {cnf.get('VMODE', '?')}")
            print(f"Hashes: {json.dumps(file_hashes(args.iso))}")
            try:
                elf = iso.find("SLUS_213.06")
                blob = iso.read(elf)
                print(f"SLUS_213.06: {len(blob)} bytes | sha256={hashlib.sha256(blob).hexdigest()}")
            except FileNotFoundError:
                print("SLUS_213.06 is missing.", file=sys.stderr)
                return 1

        if args.list:
            for entry in iso.walk():
                print(f"{entry.path}{'/' if entry.is_dir else ''}\t{entry.size}")

        if args.extract:
            entry = iso.find(args.extract)
            out = args.out or Path(entry.name)
            iso.extract(entry, out)
            print(f"Extracted {entry.path} -> {out}")

        if args.extract_all:
            for entry in iso.walk():
                iso.extract(entry, args.extract_all / entry.path)

        if args.extract_core:
            out = args.extract_core
            out.mkdir(parents=True, exist_ok=True)
            for entry in iso.walk():
                if entry.is_dir:
                    continue
                upper = entry.path.upper()
                keep = upper in DESIRED_FILES or upper.startswith("MODULES/") or upper.endswith(".IRX") or upper == "IOPRP300.IMG"
                if keep:
                    iso.extract(entry, out / entry.path)
                    print(f"Extracted {entry.path} ({entry.size} bytes)")
    finally:
        iso.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
