# CPU internals

This document explains how the three CPU cores are put together, where the
shared code ends, and how the generated tables and tests fit in. It is the
shortest path to understanding the project without reading every chip header.

## Layers

```
core/       primitive types, compiler macros, small helpers
base/       Compute<>, Bus<>, Memory<>, IO_Device<>, Pacer, StepResult
chips/      MOS6502, I8080 and I8086 cores (plus optional Z80 scaffolding)
tools/      CSV opcode sources and Python generators
tests/      per-chip functional tests, external conformance and unit tests
```

A chip is a normal C++ class, not a `UObject`/framework object:

```cpp
MOS6502 cpu;
Memory<WORD> ram(64 * 1024);
Bus<WORD> bus;
bus.Attach(&ram, 0x0000, 0xFFFF);
cpu.SetBusInstance(&bus);
cpu.Reset();
```

The CPU stores a non-owning `Bus*`. The caller owns the bus, memory and any
`IO_Device` instances. `Compute` deletes copy and move, so save states need an
explicit snapshot/restore layer.

## Compute and execution

`base/inc/compute.h` provides:

- `Run(RunMode)`, `Run()`, `RunUnpaced()`;
- `Step()`;
- `Reset()`, `Stop()`, `cycles`;
- `LoadROM()` for host-side file loading;
- `Pacer` integration for real-time execution.

`StepResult` (`base/inc/step_result.h`) is:

| Result | Meaning |
|---|---|
| `Ok` | One instruction, one REP iteration, or one serviced interrupt completed. |
| `InvalidOpcode` | The opcode was fetched but not implemented. |
| `Trap` | A host breakpoint or a missing memory bus; no instruction executed. |
| `Stopped` | The installed stop predicate matched the fetched opcode. |
| `Halted` | HLT wait state: no instruction executed and no interrupt woke the CPU. |

`Run()` returns the number of cycles consumed by that call. A missing memory
bus is handled as a host wiring error: `Step()` returns `Trap` and `Run()`
returns 0. The optional I/O bus/device of the 8080/8086 is *not* required; its
absence is defined as open-bus behavior (`0xFF` reads, ignored writes).

Stop sentinels are opt-in through a captureless predicate installed with
`SetStopPredicate()`. The predicate receives `(const CPU&, BYTE opcode)` after
the opcode is fetched and before it executes; returning true makes `Step()`
return `Stopped`. With no predicate installed, every instruction has its real
hardware behaviour (notably 8086 `HLT` waits for an interrupt). Finite-program
test fixtures install their historical sentinels:

| CPU | Test fixture predicate |
|---|---|
| MOS6502 | `RTS` with `SP == 0xFF` |
| I8080 | `RET` with `SP == 0xFFFF` |
| I8086 | `HLT` |

## Bus, memory and I/O

- `IO_Device<BusWidth>` is the virtual byte device interface.
- `Memory<BusWidth>` is a contiguous `std::vector<BYTE>` device.
- `Bus<BusWidth>` routes addresses to non-overlapping devices. Unmapped reads
  return `0xFF`; writes to unmapped addresses are ignored. Devices are
  non-owning.
- `I8080` has a separate I/O address space exposed through
  `SetDataBusInstance(Bus<WORD>*)`.
- `I8086` has an optional port device exposed through
  `SetDataBusInstance(IO_Device<WORD>*)`.

The 8086 physical bus is 20-bit: `(offset + (segment << 4)) & 0xFFFFF`. The
1 MiB `Memory<DWORD>` used by tests is just a convenient backing store; a host
is free to map smaller regions through `Bus`.

## Interrupts

All cores sample interrupts at instruction boundaries.

### MOS6502

- `AssertIRQ()` / `ClearIRQ()` — level-sensitive, masked by `I`.
- `AssertNMI()` / `ClearNMI()` — edge-triggered, not masked.
- `RequestTrap()` and `SetTrapHandler()` are host-side breakpoint hooks.
- `SetInvalidOpcodeHandler()` is called from the cold invalid-opcode path.

### I8080

- `RequestInterrupt(vector)`, `SetInterruptLine(bool)`,
  `SetInterruptVector(vector)`, `ClearInterrupt()`.
- `EI` sets `INTE` immediately but delays recognition by one instruction.
- Interrupt acknowledge clears `INTE`, pushes `PC`, and jumps to
  `vector << 3` (11 T-states).

### I8086

- `RequestInterrupt(vector)` / `RequestNmi()` / `ClearInterruptRequests()`.
- `INTR` is level-sensitive and masked by `IF`; `NMI` uses vector 2.
- `TF`, `STI`/`POPF` delay and `POP sreg`/`MOV sreg` inhibition are modeled.
- `HLT` enters a wait state (`IsHalted()`, `Step()` returns `Halted` with zero
  cycles). NMI always wakes it; INTR wakes it only when `IF=1`; the waking
  `Step()` services the interrupt with PC pointing after `HLT`. A fixture stop
  predicate can intercept `HLT` before it executes instead.
- `lastTrapVector`, `trapOccurred` and `escCount` are per-instance observability
  fields, not global state.

## CPU specifics

### MOS6502

- Public state: `PC`, `SP`, `A`, `X`, `Y`, `Status`.
- `MOS6502_OpMode` is the single mode enum; it covers memory addressing as
  well as `Implied`, `Accumulator`, `Relative` and `Invalid`.
- Generic ALU/shift/load/store handlers use `OpX<MOS6502_OpMode::...>` from
  `Operations/OpTemplates.h`.
- `RunImpl()` re-reads the reset vector (`$FFFC/$FFFD`) at the start of every
  `Run()`. This is a deliberate 6502 test convention and differs from the
  8080/8086 cores.
- Documented opcodes only; undocumented NMOS opcodes are not implemented.

### I8080

- Public state: `PC`, `SP`, `A`, `Status`, paired `B/C`, `D/E`, `H/L`.
- `SetBusInstance()` is the memory bus; `SetDataBusInstance()` is the optional
  I/O bus.
- No invalid opcodes: all 256 slots are mapped, including undocumented NOPs and
  aliases.
- `RunImpl()` refunds the three-cycle fetch and rewinds `PC` when a stop
  predicate or invalid opcode stops execution.

### I8086

- Public state: `AX/BX/CX/DX` (with `AH/AL` etc.), `SI`, `DI`, `BP`, `SP`,
  four segment registers, `PC` (the offset; the 8086 calls it IP), `Status`.
- Segmented, 20-bit physical addressing; segment overrides and prefixes are
  decoded in `Step()`.
- `Step()` fetches the ModR/M byte once and caches it; handlers consume it via
  `FetchModRM()`.
- Prefixes, REP/REPNE/REPE loops, ModR/M/group timing and documented 8086
  cycle tables are modeled. The prefetch queue and cycle-exact `tin_cycle`
  behavior are not.
- A REP-prefixed string instruction executes one iteration per `Step()`. While
  repetitions remain, `PC` stays at the instruction start so pending
  interrupts are sampled normally at the next `Step()` boundary; `IRET`
  resumes the REP with updated `CX/SI/DI`. The one-time prefix + constant
  cycle cost is charged on the completing iteration, keeping the total equal
  to the documented `9 + N*CX` formula.
- `PUSHF`/`POPF`/`LAHF`/`SAHF`/`IRET` expose normalized FLAGS: bit 1 and
  bits 12-15 are forced to one, while bits 3 and 5 read zero (matching the
  8086 and the SingleStepTests corpus).

## Generated tables

The CSV files in `tools/opcodes/` are the source of truth. The generators
produce committed headers and documentation:

| CPU | Generator | Main outputs |
|---|---|---|
| MOS6502 | `tools/gen_mos6502.py` | opcode enum, hot handler table, metadata, `INSTRUCTIONS_Main.MD`, test-side cycle table |
| I8080 | `tools/gen_i8080.py` | opcode enum, hot handler table, metadata, `INSTRUCTIONS_Main.MD`, test-side cycle table |
| I8086 | `tools/gen_i8086.py` + `tools/gen_i8086_cycles.py` | opcode enum, dispatch list, metadata, `INSTRUCTIONS_Main.MD`, CPU cycle tables, test-side cycle table |

Run the generators directly or use `--check`:

```bash
python3 tools/gen_mos6502.py
python3 tools/gen_mos6502.py --check
```

CMake runs the generators for MOS6502/I8080/I8086 and the CTest checks
`mos6502-codegen-check`, `i8080-codegen-check` and `i8086-codegen-check` fail
when committed generated files are stale. Do not edit generated headers by
hand.

The test-side cycle tables are intentionally separate from the CPU tables.
Tests compare against a copy generated from the CSV, not against the tables the
CPU itself reads. This avoids tautological cycle assertions.

## Tests

- `tests/unit` — pure helpers, status flags, generated opcode tables,
  `Bus`/`Memory`, and codegen checks.
- `tests/MOS6502`, `tests/I8080`, `tests/I8086` — ISA functional tests and
  per-chip cycle checks. CTest labels are `functional;isa;<cpu>`.
- External conformance:
  - Klaus 6502 functional test (`klaus6502`);
  - CP/M `8080PRE`/`8080EX1` (`i8080-cpm-pre`, optional long `i8080-cpm-ex1`);
  - SingleStepTests/8086 `v2_minimal/core` (`i8086-moo-core`).

Typical commands:

```bash
cmake -S . -B build -DRESIM_BUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

For the long CP/M exerciser:

```bash
cmake -S . -B build -DRESIM_BUILD_TESTING=ON -DRESIM_ENABLE_LONG_TESTS=ON
```

## Adding another CPU

1. Add `tools/opcodes/<cpu>.csv` and a generator that emits the opcode enum,
   hot dispatch table, cold metadata, documentation and a test-side cycle
   reference.
2. Add `chips/<CPU>/inc/<CPU>.h` with public registers, `Reset()`, `Step()`,
   `RunImpl()`, `DefaultClockHz()` and interrupt helpers.
3. Implement instruction handlers in `chips/<CPU>/inc/Operations/`.
4. Add a chip-level test fixture and at least one external conformance suite.
5. Wire the CMake target, generator invocation and codegen check.
6. Keep the `Step()`/`Run()` contract consistent with the existing cores:
   `Step()` executes one instruction (or one REP iteration / serviced
   interrupt), missing memory bus is `Trap`, stop sentinels are opt-in
   predicates, and `Run()` returns cycles for the current call.

## Known limitations

- No cycle-budget `Run()`; hosts that need slices should call `Step()` in a
  loop and accumulate `cycles`.
- No snapshot/restore API; `Compute` copy/move is deleted.
- 8086 prefetch queue, exact `tin_cycle` bus timing and several undefined-flag
  details are not modeled.
- 6502 undocumented opcodes, RDY and cycle-exact interrupt bus cycles are not
  modeled.
- Z80 is scaffolding only and is disabled by default
  (`-DRESIM_ENABLE_Z80=ON` enables the experimental module).
- No graphical UI or debugger; the CPU cores expose enough state for one, but
  the execution controller, breakpoints and disassembler still need to be
  written.
