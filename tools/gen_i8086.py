#!/usr/bin/env python3
"""Generate I8086 opcode artifacts from tools/opcodes/i8086.csv.

Outputs:
  chips/I8086/inc/I8086_OpCodes_Main.h
  chips/I8086/inc/I8086_OpCodesList_Main.h
  chips/I8086/inc/I8086_OpMetadata_Main.h
  chips/I8086/INSTRUCTIONS_Main.MD

Use --check to verify that the generated files are up to date without writing
anything (intended for CI).
"""

from __future__ import annotations

import argparse
import csv
import json
import re
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CHIP_ROOT = ROOT / "chips" / "I8086"
CSV_PATH = ROOT / "tools" / "opcodes" / "i8086.csv"

CSV_COLUMNS = [
    "opcode",
    "kind",
    "name",
    "mnemonic",
    "operands",
    "handler",
    "flags",
    "undocumented",
    "description",
    "encoding_note",
    "timing_8086_column",
    "base_cycles",
    "base_cycles_mem_form",
    "has_modrm",
    "notes",
]

FLAG_LETTERS = set("CZPSAODIT")
NAME_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
VALID_KINDS = {"opcode", "alias", "invalid"}


@dataclass(frozen=True)
class Op:
    opcode: int
    kind: str
    name: str
    mnemonic: str
    operands: str
    handler: str
    flags: str
    undocumented: bool
    description: str
    encoding: str
    timing: str
    base_cycles: int
    base_cycles_mem: int
    has_modrm: bool
    notes: str


def fail(message: str) -> None:
    print(f"error: {message}", file=sys.stderr)
    raise SystemExit(1)


def parse_int(row: dict[str, str], column: str) -> int:
    try:
        return int(row[column].strip(), 0)
    except ValueError:
        fail(f"invalid {column} value {row.get('name', '?')!r}")


def validate_flags(flags: str, name: str) -> None:
    if flags == "-":
        return
    for letter in flags.split(","):
        if letter == "?":
            continue
        if letter not in FLAG_LETTERS:
            fail(f"unknown flag {letter!r} for {name}")


def load_ops() -> list[Op]:
    if not CSV_PATH.is_file():
        fail(f"missing {CSV_PATH}")

    with CSV_PATH.open(newline="") as handle:
        reader = csv.DictReader(handle)
        if reader.fieldnames != CSV_COLUMNS:
            fail("CSV header must be: " + ",".join(CSV_COLUMNS))

        ops: list[Op] = []
        for row in reader:
            opcode = parse_int(row, "opcode")
            kind = row["kind"].strip()
            name = row["name"].strip()
            mnemonic = row["mnemonic"].strip()
            operands = row["operands"].strip()
            handler = row["handler"].strip()
            flags = row["flags"].strip() or "-"
            undocumented = parse_int(row, "undocumented")
            description = row["description"].strip()
            encoding = row["encoding_note"].strip()
            timing = row["timing_8086_column"].strip()
            base_cycles = parse_int(row, "base_cycles")
            base_cycles_mem = parse_int(row, "base_cycles_mem_form")
            has_modrm = parse_int(row, "has_modrm")
            notes = row["notes"].strip()

            if not 0 <= opcode <= 0xFF:
                fail(f"opcode out of range: 0x{opcode:X}")
            if kind not in VALID_KINDS:
                fail(f"invalid kind {kind!r} for 0x{opcode:02X}")
            if not NAME_RE.match(name):
                fail(f"invalid name {name!r} for 0x{opcode:02X}")
            if not mnemonic:
                fail(f"empty mnemonic for {name}")
            if not handler:
                fail(f"empty handler for {name}")
            if undocumented not in (0, 1):
                fail(f"undocumented must be 0/1 for {name}")
            if has_modrm not in (0, 1):
                fail(f"has_modrm must be 0/1 for {name}")
            if not (0 <= base_cycles <= 255 and 0 <= base_cycles_mem <= 255):
                fail(f"cycles out of range for {name}")
            validate_flags(flags, name)
            if not description:
                fail(f"empty description for {name}")

            if kind == "invalid":
                if name != "INVALID_OP" or handler != "INVALID_OP":
                    fail(f"invalid row 0x{opcode:02X} must use INVALID_OP")
            elif kind == "alias":
                if handler == "INVALID_OP":
                    fail(f"alias 0x{opcode:02X} needs a real handler")
            elif name == "INVALID_OP":
                fail(f"opcode 0x{opcode:02X} is INVALID_OP but kind=opcode")

            ops.append(Op(opcode, kind, name, mnemonic, operands, handler, flags,
                          bool(undocumented), description, encoding, timing,
                          base_cycles, base_cycles_mem, bool(has_modrm), notes))

    if len(ops) != 256:
        fail(f"expected 256 opcodes, found {len(ops)}")
    if len({op.opcode for op in ops}) != 256:
        fail("duplicate opcode in CSV")
    if set(op.opcode for op in ops) != set(range(256)):
        fail("opcode table has gaps")

    enum_ops = [op for op in ops if op.kind == "opcode" and op.name != "INVALID_OP"]
    if len({op.name for op in enum_ops}) != len(enum_ops):
        fail("duplicate enum name in opcode rows")
    alias_names = [op.name for op in ops if op.kind == "alias"]
    if len({op.name for op in enum_ops} | set(alias_names)) != len(enum_ops) + len(alias_names):
        fail("alias name collides with an opcode name")

    return ops


def cpp_string(value: str) -> str:
    return json.dumps(value, ensure_ascii=True)


def generated_header(source: str) -> list[str]:
    return [
        "//##############################################################################",
        f"// Generated by {source} from tools/opcodes/i8086.csv.",
        "// Please don't edit.",
        "//##############################################################################",
        "",
    ]


def render_enum(ops: list[Op]) -> str:
    lines = generated_header("tools/gen_i8086.py") + [
        "#pragma once",
        "",
        '#include "core/types.h"',
        "",
        "enum I8086_OpCodes_Main : BYTE {",
    ]

    current_mnemonic = None
    for op in sorted((op for op in ops if op.kind == "opcode" and op.name != "INVALID_OP"),
                     key=lambda item: (item.mnemonic, item.opcode)):
        if op.mnemonic != current_mnemonic:
            if current_mnemonic is not None:
                lines.append("")
            lines.append(f"    // {op.mnemonic}")
            current_mnemonic = op.mnemonic
        lines.append(f"    {op.name} = 0x{op.opcode:02X},")

    lines[-1] = lines[-1].removesuffix(",")
    lines += ["};", ""]
    return "\n".join(lines)


def render_handlers(ops: list[Op]) -> str:
    lines = generated_header("tools/gen_i8086.py") + [
        "#pragma once",
        "",
        '#include "core/types.h"',
        "",
        "class I8086;",
        "",
        "using I8086_OpSignature = void (*)(BYTE, I8086 &);",
        "",
        "inline constexpr I8086_OpSignature I8086_OpCodesList_Main[256] = {",
    ]
    by_opcode = sorted(ops, key=lambda item: item.opcode)
    for op in by_opcode:
        if op.kind == "invalid":
            lines.append("    nullptr,")
        else:
            lines.append(f"    I8086_{op.handler},")
    lines += ["};", ""]
    return "\n".join(lines)


def render_metadata(ops: list[Op]) -> str:
    lines = generated_header("tools/gen_i8086.py") + [
        "#pragma once",
        "",
        '#include "core/types.h"',
        "",
        "struct I8086_OpMetadata {",
        "    const char *name;",
        "    const char *mnemonic;",
        "    const char *operands;",
        "    const char *flags;",
        "    bool undocumented;",
        "    const char *description;",
        "};",
        "",
        "inline constexpr I8086_OpMetadata I8086_OpMetadata_Main[256] = {",
    ]
    for op in sorted(ops, key=lambda item: item.opcode):
        if op.kind == "invalid":
            fields = cpp_string("INVALID_OP") + ", " + cpp_string("-") + ", " + \
                     cpp_string("-") + ", " + cpp_string("-") + ", false, " + \
                     cpp_string("Invalid or undefined on the 8086")
        else:
            fields = ", ".join([
                cpp_string(op.name),
                cpp_string(op.mnemonic),
                cpp_string(op.operands),
                cpp_string(op.flags),
                "true" if op.undocumented else "false",
                cpp_string(op.description),
            ])
        lines.append(f"    {{{fields}}},")
    lines += ["};", ""]
    return "\n".join(lines)


def table_cell(value: str) -> str:
    return value.replace("|", "\\|")


def render_docs(ops: list[Op]) -> str:
    lines = [
        "# I8086 instructions",
        "",
        "Generated by `tools/gen_i8086.py` from `tools/opcodes/i8086.csv`.",
        "Do not edit by hand.",
        "",
    ]

    seen_mnemonics: set[str] = set()
    for op in sorted((op for op in ops if op.kind == "opcode" and op.name != "INVALID_OP"),
                     key=lambda item: (item.mnemonic, item.opcode)):
        if op.mnemonic in seen_mnemonics:
            continue
        seen_mnemonics.add(op.mnemonic)
        lines.append(f"- [x] {op.mnemonic} - {op.description}")

    lines += [
        "",
        "## Encodings",
        "",
        "| Opcode | Name | Mnemonic | Operands | Flags | Reg cycles | Mem cycles | ModRM | Description |",
        "|---|---|---|---|---|---:|---:|:---:|---|",
    ]
    for op in sorted(ops, key=lambda item: item.opcode):
        if op.kind == "invalid":
            name = "INVALID_OP"
            mnemonic = "-"
            operands = "-"
            description = "Invalid or undefined on the 8086"
        else:
            name = op.name
            mnemonic = op.mnemonic
            operands = op.operands or "-"
            description = op.description
            if op.kind == "alias":
                name = f"{name} *(alias)*"
                description = f"{description} (alias)"
        lines.append(
            f"| 0x{op.opcode:02X} | {table_cell(name)} | {table_cell(mnemonic)} | "
            f"{table_cell(operands)} | {table_cell(op.flags)} | {op.base_cycles} | "
            f"{op.base_cycles_mem} | {'yes' if op.has_modrm else ''} | "
            f"{table_cell(description)} |"
        )
    lines.append("")
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()

    ops = load_ops()
    outputs = {
        CHIP_ROOT / "inc" / "I8086_OpCodes_Main.h": render_enum(ops),
        CHIP_ROOT / "inc" / "I8086_OpCodesList_Main.h": render_handlers(ops),
        CHIP_ROOT / "inc" / "I8086_OpMetadata_Main.h": render_metadata(ops),
        CHIP_ROOT / "INSTRUCTIONS_Main.MD": render_docs(ops),
    }

    stale = []
    for path, content in outputs.items():
        if args.check:
            try:
                if path.read_text() != content:
                    stale.append(path)
            except FileNotFoundError:
                stale.append(path)
        else:
            path.write_text(content)

    if stale:
        for path in stale:
            print(f"ERROR: {path} is out of date; run tools/gen_i8086.py", file=sys.stderr)
        return 1

    if not args.check:
        print(f"Generated {len(outputs)} I8086 files from {CSV_PATH}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
