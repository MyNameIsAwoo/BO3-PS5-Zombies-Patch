#!/usr/bin/env python3
"""Read-only build and ELF metadata inspector for a locally dumped BO3 eboot."""

from __future__ import annotations

import argparse
import hashlib
import json
import struct
import sys
from pathlib import Path


ELF_HEADER = struct.Struct("<HHIQQQIHHHHHH")
PROGRAM_HEADER = struct.Struct("<IIQQQQQQ")
SECTION_HEADER = struct.Struct("<IIQQQQIIQQ")


class InspectError(Exception):
    pass


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def checked_slice(data: bytes, offset: int, size: int, label: str) -> bytes:
    if offset < 0 or size < 0 or offset + size > len(data):
        raise InspectError(f"{label} extends beyond the file")
    return data[offset : offset + size]


def c_string(table: bytes, offset: int) -> str:
    if offset >= len(table):
        return ""
    end = table.find(b"\0", offset)
    if end < 0:
        end = len(table)
    return table[offset:end].decode("utf-8", errors="replace")


def inspect_elf(data: bytes) -> dict[str, object]:
    if len(data) < 64 or data[:4] != b"\x7fELF":
        if data[:4] == b"SCE\0":
            raise InspectError(
                "input is an SCE/SELF container, not a decrypted ELF; "
                "this inspector does not decrypt or modify game files"
            )
        raise InspectError("input is not an ELF file")

    ident = data[:16]
    if ident[4] != 2:
        raise InspectError(f"expected ELF64, found ELF class {ident[4]}")
    if ident[5] != 1:
        raise InspectError("expected little-endian ELF")
    if ident[6] != 1:
        raise InspectError("unsupported ELF identification version")

    values = ELF_HEADER.unpack(checked_slice(data, 16, ELF_HEADER.size, "ELF header"))
    (
        elf_type,
        machine,
        version,
        entry,
        phoff,
        shoff,
        flags,
        ehsize,
        phentsize,
        phnum,
        shentsize,
        shnum,
        shstrndx,
    ) = values

    if ehsize < 64:
        raise InspectError("ELF header reports an invalid header size")
    if machine != 62:
        raise InspectError(f"expected x86-64 machine type 62, found {machine}")

    segments: list[dict[str, object]] = []
    if phnum:
        if phentsize < PROGRAM_HEADER.size:
            raise InspectError("program-header entries are smaller than ELF64 entries")
        for index in range(phnum):
            pos = phoff + index * phentsize
            p_type, p_flags, p_offset, p_vaddr, _paddr, p_filesz, p_memsz, p_align = (
                PROGRAM_HEADER.unpack(checked_slice(data, pos, PROGRAM_HEADER.size, "program header"))
            )
            checked_slice(data, p_offset, p_filesz, f"program segment {index}")
            if p_type == 1:  # PT_LOAD
                segments.append(
                    {
                        "index": index,
                        "file_offset": p_offset,
                        "virtual_address": p_vaddr,
                        "file_size": p_filesz,
                        "memory_size": p_memsz,
                        "flags": p_flags,
                        "executable": bool(p_flags & 1),
                        "alignment": p_align,
                    }
                )

    sections: list[dict[str, object]] = []
    if shnum:
        if shentsize < SECTION_HEADER.size:
            raise InspectError("section-header entries are smaller than ELF64 entries")
        if shstrndx >= shnum:
            raise InspectError("section-name string-table index is invalid")
        raw_sections = []
        for index in range(shnum):
            pos = shoff + index * shentsize
            fields = SECTION_HEADER.unpack(checked_slice(data, pos, SECTION_HEADER.size, "section header"))
            raw_sections.append(fields)

        string_section = raw_sections[shstrndx]
        string_offset, string_size = string_section[4], string_section[5]
        names = checked_slice(data, string_offset, string_size, "section-name table")

        for index, fields in enumerate(raw_sections):
            name_offset, section_type, section_flags, address, offset, size = fields[:6]
            if section_type != 8:  # SHT_NOBITS has no bytes in the file.
                checked_slice(data, offset, size, f"section {index}")
            sections.append(
                {
                    "index": index,
                    "name": c_string(names, name_offset),
                    "type": section_type,
                    "flags": section_flags,
                    "address": address,
                    "file_offset": offset,
                    "size": size,
                    "executable": bool(section_flags & 4),
                }
            )

    return {
        "format": "ELF64 little-endian",
        "machine": "x86-64",
        "elf_type": elf_type,
        "elf_version": version,
        "entry_point": entry,
        "flags": flags,
        "load_segments": segments,
        "sections": sections,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("eboot", type=Path, help="path to a locally dumped executable")
    parser.add_argument("--json", action="store_true", help="print machine-readable JSON")
    args = parser.parse_args()

    try:
        path = args.eboot
        if not path.is_file():
            raise InspectError(f"file not found: {path}")
        data = path.read_bytes()
        report = {
            "file": path.name,
            "size_bytes": len(data),
            "sha256": sha256_file(path),
            **inspect_elf(data),
        }
    except (OSError, InspectError) as exc:
        print(f"inspect_eboot: {exc}", file=sys.stderr)
        return 2

    if args.json:
        print(json.dumps(report, indent=2))
    else:
        print(f"File: {report['file']}")
        print(f"Size: {report['size_bytes']} bytes")
        print(f"SHA-256: {report['sha256']}")
        print(f"Format: {report['format']} ({report['machine']})")
        print(f"Entry point: 0x{report['entry_point']:x}")
        print("Loadable segments:")
        for segment in report["load_segments"]:
            kind = "executable" if segment["executable"] else "data"
            print(
                f"  [{segment['index']}] {kind}: file+0x{segment['file_offset']:x} "
                f"-> 0x{segment['virtual_address']:x}, {segment['file_size']} bytes"
            )
        print("Sections:")
        for section in report["sections"]:
            kind = "exec" if section["executable"] else "data"
            print(
                f"  [{section['index']}] {section['name'] or '<unnamed>'}: {kind}, "
                f"addr=0x{section['address']:x}, file+0x{section['file_offset']:x}, "
                f"size=0x{section['size']:x}"
            )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
