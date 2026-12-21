#!/usr/bin/env python3
"""Inject runtime-toggleable cheat hooks into the locally generated PS2Recomp C++.

The generated C++ is never committed. This script runs after ps2_recomp on the
player's/developer's own machine and edits five generated functions so the
classic PS2 cheat patches become real runtime switches instead of permanent
patches:

  0x1389C8  Infinite Health        swc1 $f1, 0xB20($s1)
  0x139630  Infinite Spirit        lwc1 $f1, 0xEA8($s1) instead of 0xEA0
  0x139644  Infinite Spirit        swc1 $f1, 0xEA0($s1)
  0x17C6C0  Max Link Charge        lw   $at, 0xB10($s1)
  0x17C6C8  Max Link Charge        sw   $at, 0xB14($s1)
  0x13D930  Infinite Souls Usage   nop the usage store
  0x13D974  Quick Max Souls        force the cap branch taken
  0x219B78  Extra Souls            negu -> 0 (no deduction)

It is idempotent: already-patched files are left unchanged.
Run from the project root:  python tools/apply_cheat_hooks.py [generated_dir]
"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MARKER = "GHOSTRIDER_CHEAT_HOOK"

# (file, old, new) - every old snippet must occur exactly once per file.
EDITS: list[tuple[str, str, str]] = [
    (
        "FUN_001388e0_0x1388e0.cpp",
        "    // 0x1389c8: 0x0  nop\n"
        "    ctx->pc = 0x1389c8u;\n"
        "    // NOP\n",
        "    // 0x1389c8: 0x0  nop  [GHOSTRIDER_CHEAT_HOOK: Infinite Health]\n"
        "    ctx->pc = 0x1389c8u;\n"
        "    if (ghostrider::g_cheatInfiniteHealth.load(std::memory_order_relaxed)) {\n"
        "        WRITE32(ADD32(GPR_U32(ctx, 17), 0xB20), [&]() { uint32_t _bits; std::memcpy(&_bits, &ctx->f[1], sizeof(_bits)); return _bits; }());\n"
        "    }\n"
        "    ghostrider::observeHealth(rdram, GPR_U32(ctx, 17));\n",
    ),
    (
        "FUN_00139264_0x139264.cpp",
        "    // 0x139630: 0xc6210ea0  lwc1        $f1, 0xEA0($s1)\n"
        "    ctx->pc = 0x139630u;\n"
        "    { uint32_t bits = READ32(ADD32(GPR_U32(ctx, 17), 3744)); float f; std::memcpy(&f, &bits, sizeof(f)); ctx->f[1] = f; }\n",
        "    // 0x139630: 0xc6210ea0  lwc1        $f1, 0xEA0($s1)  [GHOSTRIDER_CHEAT_HOOK: Infinite Spirit]\n"
        "    ctx->pc = 0x139630u;\n"
        "    { uint32_t cheatAddr = ADD32(GPR_U32(ctx, 17), ghostrider::g_cheatInfiniteSpirit.load(std::memory_order_relaxed) ? 3752u : 3744u); uint32_t bits = READ32(cheatAddr); float f; std::memcpy(&f, &bits, sizeof(f)); ctx->f[1] = f; }\n",
    ),
    (
        "FUN_00139264_0x139264.cpp",
        "    // 0x139644: 0x0  nop\n"
        "    ctx->pc = 0x139644u;\n"
        "    // NOP\n",
        "    // 0x139644: 0x0  nop  [GHOSTRIDER_CHEAT_HOOK: Infinite Spirit store]\n"
        "    ctx->pc = 0x139644u;\n"
        "    if (ghostrider::g_cheatInfiniteSpirit.load(std::memory_order_relaxed)) {\n"
        "        uint32_t _bits; std::memcpy(&_bits, &ctx->f[1], sizeof(_bits));\n"
        "        WRITE32(ADD32(GPR_U32(ctx, 17), 3744), _bits);\n"
        "    }\n"
        "    ghostrider::observeSpirit(rdram, GPR_U32(ctx, 17));\n",
    ),
    (
        "FUN_0017c590_0x17c590.cpp",
        "label_17c6c0:\n"
        "    // 0x17c6c0: 0x0  nop\n"
        "    ctx->pc = 0x17c6c0u;\n"
        "    // NOP\n",
        "label_17c6c0:\n"
        "    // 0x17c6c0: 0x0  nop  [GHOSTRIDER_CHEAT_HOOK: Max Link Charge load]\n"
        "    ctx->pc = 0x17c6c0u;\n"
        "    if (ghostrider::g_cheatMaxLinkCharge.load(std::memory_order_relaxed)) {\n"
        "        SET_GPR_S32(ctx, 1, (int32_t)READ32(ADD32(GPR_U32(ctx, 17), 0xB10)));\n"
        "    }\n",
    ),
    (
        "FUN_0017c590_0x17c590.cpp",
        "label_17c6c8:\n"
        "    // 0x17c6c8: 0x0  nop\n"
        "    ctx->pc = 0x17c6c8u;\n"
        "    // NOP\n",
        "label_17c6c8:\n"
        "    // 0x17c6c8: 0x0  nop  [GHOSTRIDER_CHEAT_HOOK: Max Link Charge store]\n"
        "    ctx->pc = 0x17c6c8u;\n"
        "    if (ghostrider::g_cheatMaxLinkCharge.load(std::memory_order_relaxed)) {\n"
        "        WRITE32(ADD32(GPR_U32(ctx, 17), 0xB14), GPR_U32(ctx, 1));\n"
        "    }\n"
        "    ghostrider::observeLink(rdram, GPR_U32(ctx, 17));\n",
    ),
    (
        "FUN_0013d910_0x13d910.cpp",
        "        // 0x13d930: 0xae020b0c  sw          $v0, 0xB0C($s0) (Delay Slot)\n"
        "        WRITE32(ADD32(GPR_U32(ctx, 16), 2828), GPR_U32(ctx, 2));\n",
        "        // 0x13d930: 0xae020b0c  sw          $v0, 0xB0C($s0) (Delay Slot)  [GHOSTRIDER_CHEAT_HOOK: Infinite Souls Usage]\n"
        "        if (!ghostrider::g_cheatInfiniteSouls.load(std::memory_order_relaxed)) {\n"
        "            WRITE32(ADD32(GPR_U32(ctx, 16), 2828), GPR_U32(ctx, 2));\n"
        "        }\n",
    ),
    (
        "FUN_0013d910_0x13d910.cpp",
        "        const bool branch_taken_0x13d974 = (GPR_U64(ctx, 2) != GPR_U64(ctx, 0));\n",
        "        // [GHOSTRIDER_CHEAT_HOOK: Quick Max Souls - patch nops bnel so the cap store always runs]\n"
        "        const bool branch_taken_0x13d974 = ghostrider::g_cheatQuickMaxSouls.load(std::memory_order_relaxed) || (GPR_U64(ctx, 2) != GPR_U64(ctx, 0));\n",
    ),
    (
        "FUN_00219ac0_0x219ac0.cpp",
        "    // 0x219b78: 0x102823  negu        $a1, $s0\n"
        "    ctx->pc = 0x219b78u;\n"
        "    SET_GPR_S32(ctx, 5, (int32_t)SUB32(GPR_U32(ctx, 0), GPR_U32(ctx, 16)));\n",
        "    // 0x219b78: 0x102823  negu        $a1, $s0  [GHOSTRIDER_CHEAT_HOOK: Extra Souls]\n"
        "    ctx->pc = 0x219b78u;\n"
        "    SET_GPR_S32(ctx, 5, ghostrider::g_cheatExtraSouls.load(std::memory_order_relaxed) ? 0 : (int32_t)SUB32(GPR_U32(ctx, 0), GPR_U32(ctx, 16)));\n",
    ),
]

INCLUDE_AFTER = '#include "ps2_stubs.h"\n'


def patch_file(path: Path, edits: list[tuple[str, str, str]]) -> bool:
    text = path.read_text(encoding="utf-8", errors="surrogateescape").replace("\r\n", "\n")
    changed = False
    if "#include \"ghostrider_cheats.h\"" not in text:
        if INCLUDE_AFTER not in text:
            raise SystemExit(f"[cheat-hooks] include anchor missing in {path.name}")
        text = text.replace(INCLUDE_AFTER, INCLUDE_AFTER + "#include \"ghostrider_cheats.h\"\n", 1)
        changed = True
    for old, new in edits:
        count = text.count(old)
        if count == 1:
            text = text.replace(old, new, 1)
            changed = True
        elif count == 0 and new in text:
            continue  # already patched
        else:
            raise SystemExit(
                f"[cheat-hooks] expected one match in {path.name}, found {count} for:\n{old[:160]}"
            )
    if changed:
        path.write_text(text, encoding="utf-8", errors="surrogateescape", newline="\n")
    return changed


def main() -> int:
    gen = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "generated"
    if not (gen / "register_functions.cpp").exists():
        raise SystemExit(f"[cheat-hooks] generated sources not found in {gen}")
    by_file: dict[str, list[tuple[str, str, str]]] = {}
    for name, old, new in EDITS:
        by_file.setdefault(name, []).append((old, new))
    patched = 0
    for name, edits in by_file.items():
        if patch_file(gen / name, edits):
            patched += 1
        else:
            print(f"[cheat-hooks] up to date: {name}")
    print(f"[cheat-hooks] done: {patched} file(s) updated")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
