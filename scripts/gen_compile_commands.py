#!/usr/bin/env python3
"""Gera compile_commands.json a partir dos CXXFLAGS do Makefile (IntelliSense / Ctrl+Click)."""

from __future__ import annotations

import json
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

INCLUDES = [
    "-I.",
    "-Ihal",
    "-Ikernel/include",
    "-Ikernel/memoria/include",
    "-Ikernel/processo/include",
    "-Ikernel/mensagem",
    "-Ikernel/virtual_fs",
    "-Ikernel/syscall",
    "-Ikernel/loader",
    "-Ikernel/testes",
    "-Ikernel/util",
    "-Ilib/include",
    "-Iarch/x86/cpu",
    "-Iarch/x86/interrupt",
    "-Iarch/x86/boot",
    "-Ikernel/adaptadores",
    "-Idrivers/console/include",
    "-Idrivers/fat/include",
    "-Idrivers/iso9660/include",
    "-Idrivers/hdd/include",
    "-Idrivers/ide/include",
    "-Idrivers/timer/include",
]

FLAGS = [
    "-Wall",
    "-w",
    "-O0",
    "-fpermissive",
    "-fno-exceptions",
    "-fno-builtin",
    "-ffreestanding",
    "-m32",
    "-DFESO_ARCH_X86",
    "-D__i386__",
] + INCLUDES

SKIP_DIRS = {
    "build",
    "docs",
    ".git",
    "tests/host",  # Catch2 / host tests usam outro toolchain
}


def achar_compilador() -> str:
    candidatos = [
        ROOT / "build/cross/bin/i386-elf-g++",
        Path("/opt/cross/bin/i386-elf-g++"),
    ]
    for c in candidatos:
        if c.is_file() and os.access(c, os.X_OK):
            return str(c)
    return "i386-elf-g++"


def fontes() -> list[Path]:
    out: list[Path] = []
    for p in ROOT.rglob("*.cpp"):
        rel = p.relative_to(ROOT)
        if any(str(rel).startswith(s + "/") or str(rel) == s for s in SKIP_DIRS):
            continue
        if "tests/host" in rel.parts:
            continue
        out.append(p)
    return sorted(out)


def main() -> None:
    cxx = achar_compilador()
    db = []
    for src in fontes():
        rel = src.relative_to(ROOT)
        # Apps/drivers precisam do próprio include/
        extra: list[str] = []
        parts = rel.parts
        if parts[0] == "drivers" and len(parts) >= 2:
            inc = ROOT / "drivers" / parts[1] / "include"
            if inc.is_dir():
                extra.append(f"-I{inc.relative_to(ROOT)}")
        if parts[0] == "apps" and len(parts) >= 2:
            app_dir = ROOT / "apps" / parts[1]
            extra.append(f"-I{app_dir.relative_to(ROOT)}")

        command = " ".join([cxx, "-c", *FLAGS, *extra, "-o", "/dev/null", str(rel)])
        db.append(
            {
                "directory": str(ROOT),
                "command": command,
                "file": str(rel),
            }
        )

    out = ROOT / "compile_commands.json"
    out.write_text(json.dumps(db, indent=2) + "\n", encoding="utf-8")
    print(f"Escrito {out} ({len(db)} unidades)")


if __name__ == "__main__":
    main()
