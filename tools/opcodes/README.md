# Opcode metadata

`mos6502.csv` is the single source of truth for the MOS6502 instruction set.
`tools/gen_mos6502.py` generates:

- `chips/MOS6502/inc/MOS6502_OpCodes_Main.h` — opcode enum;
- `chips/MOS6502/inc/MOS6502_OpNames_Main.h` — 256-slot names table (tests/docs);
- `chips/MOS6502/inc/MOS6502_OpHandlers_Main.h` — 256-slot hot dispatch table;
- `chips/MOS6502/inc/MOS6502_OpMetadata_Main.h` — cold metadata table;
- `chips/MOS6502/INSTRUCTIONS_Main.MD` — instruction list and encoding table;
- `tests/MOS6502/inc/MOS6502_CycleReferenceTable.h` — independent test-side
  table of base/page-cross/branch-taken cycles and instruction lengths.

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

## I8080

`i8080.csv` is the single source of truth for the I8080 instruction set.
`tools/gen_i8080.py` generates:

- `chips/I8080/inc/I8080_OpCodes_Main.h` — opcode enum;
- `chips/I8080/inc/I8080_OpHandlers_Main.h` — 256-slot hot dispatch table;
- `chips/I8080/inc/I8080_OpMetadata_Main.h` — cold metadata table;
- `chips/I8080/INSTRUCTIONS_Main.MD` — instruction list and encoding table;
- `tests/I8080/inc/I8080_CycleReferenceTable.h` — independent test-side table
  of base/taken T-states and instruction lengths.

### Columns

| Column | Meaning |
|---|---|
| `opcode` | Opcode value, hex (`0x80`). |
| `name` | Enum name, preserved from the existing `I8080_OpCodes_Main` (`ADD_B`, `MOV_A_M`, `DAD_SP`, …). |
| `mnemonic` | CPU mnemonic (`ADD`, `MOV`, `JNZ`, …). |
| `operands` | Human-readable operands (`A,B`, `A,nn`, `nn`, `PSW`, …). |
| `handler` | Handler expression used by the hot table. Currently a wrapper (`I8080_ADD_B`); later a template (`OpADD<Reg::B>`). |
| `bytes` | Instruction length in bytes (1–3). |
| `cycles` | Base / not-taken T-states. |
| `cycles_taken` | Taken T-states for conditional `RET`/`CALL`; `0` when not applicable. |
| `flags` | Affected flags: `C`, `Z`, `P`, `S`, `A` (auxiliary carry); `-` for none. |
| `undocumented` | `1` for undocumented NOPs and aliases (`NOP_08`, `JMP_CB`, `RET_D9`, `CALL_DD`, …). |
| `description` | Human-readable description used by generated documentation and enum comments. |

The hot table uses the handler column verbatim, so B5 only has to replace
`I8080_ADD_B` with `OpADD<Reg::B>` in the CSV.

### Usage

```bash
python3 tools/gen_i8080.py          # regenerate
python3 tools/gen_i8080.py --check  # CI: fail if generated files are stale
```

CMake runs the generator during configure for the I8080 chip.
The `i8080-codegen-check` CTest enforces that generated files are current.

Do not edit the generated files by hand.

## I8086

`i8086.csv` is the single source of truth for the I8086 instruction set and
its documented 8086 timings. `tools/gen_i8086.py` generates:

- `chips/I8086/inc/I8086_OpCodes_Main.h` — opcode enum;
- `chips/I8086/inc/I8086_OpCodesList_Main.h` — 256-slot hot dispatch table;
- `chips/I8086/inc/I8086_OpMetadata_Main.h` — cold metadata table;
- `chips/I8086/INSTRUCTIONS_Main.MD` — instruction list and encoding table.

`tools/gen_i8086_cycles.py` reads the timing columns from the same CSV and
generates the CPU and independent test-side cycle tables.

### Columns

| Column | Meaning |
|---|---|
| `opcode` | Opcode value, hex (`0x80`). |
| `kind` | `opcode`, `alias` (8086 alias encoding) or `invalid`. |
| `name` | Enum name for `opcode` rows; human-readable alias name otherwise. |
| `mnemonic` | CPU mnemonic (`ADD`, `MOV`, `JO`, `GRP1`, …). |
| `operands` | Human-readable operands (`Eb,Gb`, `AL,imm8`, `rel8`, …). |
| `handler` | Handler suffix used by the hot table (`ADD_Eb_Gb` → `I8086_ADD_Eb_Gb`). |
| `flags` | Affected flags (`C,Z,P,S,O,A,D,I,T`), `-` for none, `?` for variable/undefined. |
| `undocumented` | `1` for undocumented instructions and 8086 aliases. |
| `description` | Human-readable description used by generated documentation. |
| `encoding_note` | Encoding summary (`mod-reg-r/m`, `imm8`, `one byte`, …). |
| `timing_8086_column` | Documentation text for the 8086 timing column. |
| `base_cycles` | Register-form base clocks. |
| `base_cycles_mem_form` | Memory-form base clocks before EA. |
| `has_modrm` | `1` when the opcode consumes a ModR/M byte. |
| `notes` | Timing / provenance notes. |

The I8086-specific aliases (`0x60–0x6F`, `0x82`, `C0/C1/C8/C9`), `POP CS`
(`0x0F`) and `SALC` (`0xD6`) are rows in the same table. Their enum names are
not emitted for aliases, but their metadata and dispatch entries are.

### Usage

```bash
python3 tools/gen_i8086.py          # regenerate enum/table/metadata/docs
python3 tools/gen_i8086.py --check  # CI: fail if generated files are stale
```

The `i8086-codegen-check` CTest enforces that generated files are current.
The committed files are generated; do not edit them by hand.
