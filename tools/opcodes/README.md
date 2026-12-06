# Opcode metadata

`mos6502.csv` is the single source of truth for the MOS6502 instruction set.
`tools/gen_mos6502.py` generates:

- `chips/MOS6502/inc/MOS6502_OpCodes_Main.h` — opcode enum;
- `chips/MOS6502/inc/MOS6502_OpNames_Main.h` — 256-slot names table (tests/docs);
- `chips/MOS6502/inc/MOS6502_OpHandlers_Main.h` — 256-slot hot dispatch table;
- `chips/MOS6502/inc/MOS6502_OpMetadata_Main.h` — cold metadata table;
- `chips/MOS6502/INSTRUCTIONS_Main.MD` — instruction list and encoding table.

## Columns

| Column | Meaning |
|---|---|
| `opcode` | Opcode value, hex (`0x69`). |
| `mnemonic` | CPU mnemonic (`ADC`, `LDA`, …). |
| `mode` | Full mode: `Implied`, `Accumulator`, `Immediate`, `ZeroPage`, `ZeroPage_X`, `ZeroPage_Y`, `Absolute`, `Absolute_X`, `Absolute_Y`, `Indirect`, `Indirect_X`, `Indirect_Y`, `Relative`. |
| `bytes` | Instruction length in bytes. |
| `base_cycles` | Base cycles without page-cross/branch penalties. |
| `page_cross` | Extra cycle on page crossing (0/1). |
| `branch_taken` | Extra cycle when a branch is taken (0/1). |
| `description` | Human-readable description used by generated documentation. |

The enum name is derived as `<mnemonic>_<mode suffix>`:
`ADC` + `Immediate` → `ADC_IM`, `LDA` + `ZeroPage_X` → `LDA_ZPX`.

The hot table does not use runtime modes. Operations with a generic
`PerformX(cpu, mode)` body use the `OpX<Mode>` template from
`Operations/OpTemplates.h` (for example `OpADC<MOS6502_AddressingMode::Immediate>`).
Unique handlers keep their `MOS6502_<name>` function.

## Usage

```bash
python3 tools/gen_mos6502.py          # regenerate
python3 tools/gen_mos6502.py --check  # CI: fail if generated files are stale
```

CMake runs the generator during configure for the MOS6502 chip.
The `mos6502-codegen-check` CTest enforces that generated files are current.

Do not edit the generated files by hand.
