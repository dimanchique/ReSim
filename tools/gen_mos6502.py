#!/usr/bin/env python3
"""Generate MOS6502 opcode sources from tools/opcodes/mos6502.csv.

The CSV is the single source of truth for opcode -> handler, metadata and
documentation. Generated files:

    chips/MOS6502/inc/MOS6502_OpCodes_Main.h
    chips/MOS6502/inc/MOS6502_OpNames_Main.h
    chips/MOS6502/inc/MOS6502_OpMetadata_Main.h
    chips/MOS6502/INSTRUCTIONS_Main.MD
    tests/MOS6502/inc/MOS6502_CycleReferenceTable.h

Use --check to verify that the generated files are up to date without writing
anything (intended for CI).
"""

from __future__ import annotations

import argparse
import csv
import sys
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CHIP_ROOT = ROOT / "chips" / "MOS6502"
CSV_PATH = ROOT / "tools" / "opcodes" / "mos6502.csv"

MODE_TO_SUFFIX = {
    "Implied": "IMPL",
    "Accumulator": "ACC",
    "Immediate": "IM",
    "ZeroPage": "ZP",
    "ZeroPage_X": "ZPX",
    "ZeroPage_Y": "ZPY",
    "Absolute": "ABS",
    "Absolute_X": "ABSX",
    "Absolute_Y": "ABSY",
    "Indirect": "IND",
    "Indirect_X": "INDX",
    "Indirect_Y": "INDY",
    "Relative": "REL",
}

MODE_TO_BYTES = {
    "Implied": 1,
    "Accumulator": 1,
    "Immediate": 2,
    "ZeroPage": 2,
    "ZeroPage_X": 2,
    "ZeroPage_Y": 2,
    "Absolute": 3,
    "Absolute_X": 3,
    "Absolute_Y": 3,
    "Indirect": 3,
    "Indirect_X": 2,
    "Indirect_Y": 2,
    "Relative": 2,
}

CPP_MODES = {
    "Implied": "MOS6502_OpMode::Implied",
    "Accumulator": "MOS6502_OpMode::Accumulator",
    "Immediate": "MOS6502_OpMode::Immediate",
    "ZeroPage": "MOS6502_OpMode::ZeroPage",
    "ZeroPage_X": "MOS6502_OpMode::ZeroPage_X",
    "ZeroPage_Y": "MOS6502_OpMode::ZeroPage_Y",
    "Absolute": "MOS6502_OpMode::Absolute",
    "Absolute_X": "MOS6502_OpMode::Absolute_X",
    "Absolute_Y": "MOS6502_OpMode::Absolute_Y",
    "Indirect": "MOS6502_OpMode::Indirect",
    "Indirect_X": "MOS6502_OpMode::Indirect_X",
    "Indirect_Y": "MOS6502_OpMode::Indirect_Y",
    "Relative": "MOS6502_OpMode::Relative",
}

ADDRESSING_MODES = {
    "Accumulator": "MOS6502_AddressingMode::Accumulator",
    "Immediate": "MOS6502_AddressingMode::Immediate",
    "ZeroPage": "MOS6502_AddressingMode::ZeroPage",
    "ZeroPage_X": "MOS6502_AddressingMode::ZeroPage_X",
    "ZeroPage_Y": "MOS6502_AddressingMode::ZeroPage_Y",
    "Absolute": "MOS6502_AddressingMode::Absolute",
    "Absolute_X": "MOS6502_AddressingMode::Absolute_X",
    "Absolute_Y": "MOS6502_AddressingMode::Absolute_Y",
    "Indirect_X": "MOS6502_AddressingMode::Indirect_X",
    "Indirect_Y": "MOS6502_AddressingMode::Indirect_Y",
}

# Mnemonics that have a generic PerformX(cpu, mode) body and therefore use
# the OpX<Mode> template instead of a hand-written wrapper.
GENERIC_HANDLERS = {
    "ADC", "AND", "ASL", "BIT", "CMP", "CPX", "CPY", "DEC", "EOR",
    "INC", "LDA", "LDX", "LDY", "LSR", "ORA", "ROL", "ROR", "SBC",
    "STA", "STX", "STY",
}


@dataclass(frozen=True)
class Op:
    opcode: int
    mnemonic: str
    mode: str
    bytes: int
    base_cycles: int
    page_cross: int
    branch_taken: int
    description: str

    @property
    def enum_name(self) -> str:
        return f"{self.mnemonic}_{MODE_TO_SUFFIX[self.mode]}"


def fail(message: str) -> None:
    print(f"ERROR: {message}", file=sys.stderr)
    raise SystemExit(1)


def parse_opcode(value: str) -> int:
    try:
        opcode = int(value, 0)
    except ValueError:
        fail(f"invalid opcode {value!r}")
    if not 0 <= opcode <= 0xFF:
        fail(f"opcode out of range: {value!r}")
    return opcode


def load_ops() -> list[Op]:
    if not CSV_PATH.is_file():
        fail(f"missing metadata file: {CSV_PATH}")

    ops: list[Op] = []
    with CSV_PATH.open(newline="") as file:
        reader = csv.DictReader(file)
        required = {
            "opcode", "mnemonic", "mode", "bytes", "base_cycles",
            "page_cross", "branch_taken", "description",
        }
        if reader.fieldnames is None or not required.issubset(reader.fieldnames):
            fail(f"CSV header must contain: {', '.join(sorted(required))}")

        for line, row in enumerate(reader, start=2):
            mnemonic = (row["mnemonic"] or "").strip().upper()
            mode = (row["mode"] or "").strip()
            description = (row["description"] or "").strip()
            if not mnemonic or not mnemonic.replace("_", "").isalnum():
                fail(f"line {line}: invalid mnemonic {row['mnemonic']!r}")
            if mode not in MODE_TO_SUFFIX:
                fail(f"line {line}: unknown mode {mode!r}")
            if not description:
                fail(f"line {line}: empty description")

            opcode = parse_opcode(row["opcode"])
            bytes_ = int(row["bytes"])
            base_cycles = int(row["base_cycles"])
            page_cross = int(row["page_cross"])
            branch_taken = int(row["branch_taken"])

            if bytes_ != MODE_TO_BYTES[mode]:
                fail(f"line {line}: bytes {bytes_} does not match mode {mode}")
            if base_cycles <= 0:
                fail(f"line {line}: base_cycles must be positive")
            if page_cross not in (0, 1):
                fail(f"line {line}: page_cross must be 0 or 1")
            if branch_taken not in (0, 1):
                fail(f"line {line}: branch_taken must be 0 or 1")

            ops.append(Op(
                opcode=opcode,
                mnemonic=mnemonic,
                mode=mode,
                bytes=bytes_,
                base_cycles=base_cycles,
                page_cross=page_cross,
                branch_taken=branch_taken,
                description=description,
            ))

    if not ops:
        fail("metadata file contains no opcodes")

    by_opcode = {op.opcode: op for op in ops}
    if len(by_opcode) != len(ops):
        fail("duplicate opcode in metadata")

    by_enum = {op.enum_name: op for op in ops}
    if len(by_enum) != len(ops):
        fail("duplicate generated enum name in metadata")

    return ops


def render_enum(ops: list[Op]) -> str:
    lines = [
        "//##############################################################################",
        "// Generated by tools/gen_mos6502.py from tools/opcodes/mos6502.csv.",
        "// Please don't edit.",
        "//##############################################################################",
        "",
        "#pragma once",
        "",
        '#include "core/types.h"',
        "",
        "enum MOS6502_OpCodes_Main : BYTE {",
    ]

    last_mnemonic = None
    for op in ops:
        if op.mnemonic != last_mnemonic:
            if last_mnemonic is not None:
                lines.append("")
            lines.append(f"    // {op.mnemonic} - {op.description}")
            last_mnemonic = op.mnemonic
        lines.append(f"    {op.enum_name} = 0x{op.opcode:02X},")

    # Drop the trailing comma from the final enumerator.
    lines[-1] = lines[-1].removesuffix(",")
    lines.append("};")
    lines.append("")
    return "\n".join(lines)


def render_op_names(ops: list[Op]) -> str:
    by_opcode = {op.opcode: op for op in ops}
    entries: list[str] = []
    for opcode in range(256):
        op = by_opcode.get(opcode)
        entries.append(f"ADD_CALL({op.enum_name if op else 'INVALID_OP'})")

    lines = [
        "//##############################################################################",
        "// Generated by tools/gen_mos6502.py from tools/opcodes/mos6502.csv.",
        "// Please don't edit.",
        "// X-macro list: define ADD_CALL(x) before including this file.",
        "//##############################################################################",
        "",
    ]

    width = max(len(entry) for entry in entries) + 3
    for start in range(0, len(entries), 5):
        row = entries[start:start + 5]
        lines.append("".join((entry + ",").ljust(width) for entry in row).rstrip())

    lines.append("")
    return "\n".join(lines)


def handler_expression(op: Op) -> str:
    if op.mnemonic in GENERIC_HANDLERS:
        mode = ADDRESSING_MODES[op.mode]
        return f"&Op{op.mnemonic}<{mode}>"
    return f"&MOS6502_{op.enum_name}"


def render_handler_table(ops: list[Op]) -> str:
    by_opcode = {op.opcode: op for op in ops}
    lines = [
        "//##############################################################################",
        "// Generated by tools/gen_mos6502.py from tools/opcodes/mos6502.csv.",
        "// Please don't edit.",
        "// Internal hot dispatch table: include only from MOS6502.cpp.",
        "//##############################################################################",
        "",
        "#pragma once",
        "",
        "#include <iterator>",
        "",
        '#include "Operations/OpTemplates.h"',
        "",
        "inline constexpr MOS6502_OpHandler MOS6502_OpHandlers_Main[256] = {",
    ]

    for opcode in range(256):
        op = by_opcode.get(opcode)
        expression = handler_expression(op) if op else "nullptr"
        lines.append(f"    /* 0x{opcode:02X} */ {expression},")

    lines += [
        "};",
        "",
        "static_assert(std::size(MOS6502_OpHandlers_Main) == 256,",
        '              "handler table must cover the whole 8-bit space");',
        "",
    ]
    return "\n".join(lines)


def render_metadata(ops: list[Op]) -> str:
    by_opcode = {op.opcode: op for op in ops}
    lines = [
        "//##############################################################################",
        "// Generated by tools/gen_mos6502.py from tools/opcodes/mos6502.csv.",
        "// Please don't edit.",
        "//##############################################################################",
        "",
        "#pragma once",
        "",
        '#include <iterator>',
        "",
        '#include "MOS6502_OpMetadata.h"',
        "",
        "inline constexpr MOS6502_OpMetadata MOS6502_OpMetadata_Main[256] = {",
    ]

    for opcode in range(256):
        op = by_opcode.get(opcode)
        if op is None:
            lines.append(
                "    /* 0x%02X */ {MOS6502_OpMode::Invalid, 0, 0, 0, 0, nullptr}," % opcode
            )
            continue
        lines.append(
            '    /* 0x%02X */ {%s, %d, %d, %d, %d, "%s"},'
            % (
                opcode,
                CPP_MODES[op.mode],
                op.bytes,
                op.base_cycles,
                op.page_cross,
                op.branch_taken,
                op.mnemonic,
            )
        )

    lines += [
        "};",
        "",
        "static_assert(std::size(MOS6502_OpMetadata_Main) == 256,",
        '              "metadata table must cover the whole 8-bit space");',
        "",
    ]
    return "\n".join(lines)


def _emit_u8_array(name: str, values: list[int]) -> str:
    lines = [f"inline constexpr U8 {name}[256] = {{"]
    for start in range(0, 256, 16):
        lines.append("    " + ", ".join(str(v) for v in values[start:start + 16]) + ",")
    lines.append("};")
    return "\n".join(lines)


def render_cycle_reference(ops: list[Op]) -> str:
    base = [0] * 256
    page_cross = [0] * 256
    branch_taken = [0] * 256
    bytes_ = [0] * 256
    for op in ops:
        base[op.opcode] = op.base_cycles
        page_cross[op.opcode] = op.page_cross
        branch_taken[op.opcode] = op.branch_taken
        bytes_[op.opcode] = op.bytes

    lines = [
        "//##############################################################################",
        "// Generated by tools/gen_mos6502.py from tools/opcodes/mos6502.csv.",
        "// Test-side independent cycle reference. Please don't edit.",
        "//##############################################################################",
        "",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        "namespace MOS6502CycleReferenceTable {",
        "",
        "using U8 = std::uint8_t;",
        "",
        _emit_u8_array("BaseCycles", base),
        "",
        _emit_u8_array("PageCrossCycles", page_cross),
        "",
        _emit_u8_array("BranchTakenCycles", branch_taken),
        "",
        _emit_u8_array("Bytes", bytes_),
        "",
        "}  // namespace MOS6502CycleReferenceTable",
        "",
    ]
    return "\n".join(lines)


def render_documentation(ops: list[Op]) -> str:
    seen: set[str] = set()
    lines = [
        "# MOS6502 instructions",
        "",
        "Generated by `tools/gen_mos6502.py` from `tools/opcodes/mos6502.csv`.",
        "Do not edit by hand.",
        "",
    ]
    for op in ops:
        if op.mnemonic in seen:
            continue
        seen.add(op.mnemonic)
        lines.append(f"- [x] {op.mnemonic} - {op.description}")

    lines += [
        "",
        "## Encodings",
        "",
        "| Opcode | Mnemonic | Mode | Bytes | Base cycles | +Page | +Branch |",
        "|---:|---|---|---:|---:|---:|---:|",
    ]
    for op in sorted(ops, key=lambda item: item.opcode):
        lines.append(
            f"| 0x{op.opcode:02X} | {op.mnemonic} | {op.mode} | {op.bytes} | "
            f"{op.base_cycles} | {op.page_cross} | {op.branch_taken} |"
        )
    lines.append("")
    return "\n".join(lines)


def outputs(ops: list[Op]) -> dict[Path, str]:
    return {
        CHIP_ROOT / "inc" / "MOS6502_OpCodes_Main.h": render_enum(ops),
        CHIP_ROOT / "inc" / "MOS6502_OpNames_Main.h": render_op_names(ops),
        CHIP_ROOT / "inc" / "MOS6502_OpHandlers_Main.h": render_handler_table(ops),
        CHIP_ROOT / "inc" / "MOS6502_OpMetadata_Main.h": render_metadata(ops),
        CHIP_ROOT / "INSTRUCTIONS_Main.MD": render_documentation(ops),
        ROOT / "tests" / "MOS6502" / "inc" / "MOS6502_CycleReferenceTable.h":
            render_cycle_reference(ops),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true",
                        help="verify generated files without writing them")
    args = parser.parse_args()

    ops = load_ops()
    generated = outputs(ops)

    if args.check:
        stale: list[Path] = []
        for path, content in generated.items():
            if not path.is_file() or path.read_text() != content:
                stale.append(path)
        if stale:
            print("Generated MOS6502 files are stale:", file=sys.stderr)
            for path in stale:
                print(f"  {path.relative_to(ROOT)}", file=sys.stderr)
            print("Run: python3 tools/gen_mos6502.py", file=sys.stderr)
            return 1
        print(f"MOS6502 generated files are up to date ({len(ops)} opcodes).")
        return 0

    for path, content in generated.items():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content)
        print(f"generated {path.relative_to(ROOT)}")
    print(f"MOS6502 metadata: {len(ops)} opcodes.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
