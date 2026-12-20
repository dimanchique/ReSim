# ReSim - Retro Computing Simulator

**ReSim** is a C++17 emulation framework for classic microprocessors. It
provides a shared execution/bus/test infrastructure and independent cores for
the MOS6502, Intel 8080 and Intel 8086.

## Status

| Processor | Status |
|---|---|
| **MOS6502** | Completed (documented opcodes; Klaus functional test passes) |
| **Intel 8080** | Completed (all 256 slots mapped, including undocumented aliases) |
| **Intel 8086** | Completed core (documented opcodes; SingleStepTests `v2_minimal/core` passes) |
| **Z80** | Experimental scaffolding; disabled by default |

The 8086 core does not model the prefetch queue or cycle-exact `tin_cycle` bus
timing. See [Current Limitations](#current-limitations).

## Prerequisites

- C++17 compiler (GCC, Clang or MSVC)
- CMake 3.22+
- Python 3 (opcode table generation)
- Network access on first configure for GoogleTest (`FetchContent`)

## Building

```bash
cmake -S . -B build
cmake --build build -j
```

With tests:

```bash
cmake -S . -B build -DRESIM_BUILD_TESTING=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Useful options:

```bash
-DRESIM_BUILD_TESTING=ON          # build tests
-DRESIM_ENABLE_LONG_TESTS=ON      # include the long 8080EX1 CP/M test
-DRESIM_ENABLE_Z80=ON             # build the experimental Z80 module
```

Test executables are built separately:

- `build/tests/MOS6502/mos6502-test`
- `build/tests/I8080/i8080-test`
- `build/tests/I8086/i8086-test`
- `build/tests/unit/resim-unit-tests`

## Architecture

```
ReSim/
├── base/inc          # Compute<>, Bus<>, Memory<>, IO_Device<>, Pacer
├── core/             # primitive types, compiler macros, small helpers
├── chips/
│   ├── MOS6502/      # 6502 core + generated tables
│   ├── I8080/        # 8080 core + generated tables
│   ├── I8086/        # 8086 core + generated tables
│   └── Z80/          # experimental scaffolding (optional)
├── tools/            # CSV opcode sources and Python generators
├── tests/            # unit, functional, conformance and codegen checks
├── applications/     # Wozmon, EhBASIC, CP/M
└── docs/             # architecture and internals notes
```

The CPU cores are plain C++ classes. They do not own memory or devices; the
host owns the `Bus`, `Memory` and `IO_Device` instances.

See [`docs/cpu-internals.md`](docs/cpu-internals.md) for the shared `Step`/
`Run` contract, bus model, interrupt handling, code generation and test
architecture.

## Example Usage

```cpp
#include <cstdio>

#include "MOS6502.h"
#include "MOS6502_OpCodes_Main.h"

Memory<WORD> ram(64 * 1024);
Bus<WORD> bus;
MOS6502 cpu;

ram.Reset();                        // fill with 0xFF
bus.Attach(&ram, 0x0000, 0xFFFF);   // map RAM over the whole address space
cpu.SetBusInstance(&bus);           // attach the memory bus

cpu.LoadROM("program.bin", ram);    // load binary; LoadROM() calls Reset()
// Optional: finite-program stop predicate (default: run real instructions).
cpu.SetStopPredicate([](const MOS6502 &state, BYTE opcode) {
    return opcode == MOS6502_OpCodes_Main::RTS_IMPL && state.SP == 0xFF;
});
const U32 cycles = cpu.RunUnpaced(); // run until stopped / halted / error

std::printf("Completed in %u cycles\n", cycles);
std::printf("A=0x%02X PC=0x%04X\n", cpu.A, cpu.PC);
```

`Run()` throttles the CPU to its default clock (1 MHz for MOS6502, 2 MHz for
I8080, 5 MHz for I8086). Use `SetClockHz()` to override it, or `RunUnpaced()`
to run as fast as possible in tests and fast-forward scenarios.

Direct single-stepping uses `Step()`:

```cpp
cpu.Reset();
cpu.PC = 0x0200;
const StepResult result = cpu.Step();
```

A missing memory bus is reported as `StepResult::Trap`; `Run()` returns 0 in
that case. The optional 8080/8086 I/O bus is not required — an absent I/O bus
behaves as an open bus.

## Demos and I/O Support

`applications/` contains runnable examples:

- **EhBASIC 2.22** (`MOS6502`) — `6502-eh-basic`
- **Wozmon** (`MOS6502`) — `6502-wozmon`
- **CP/M 2.2** (`I8080`) — `8080-cpm`

```bash
cmake --build build --target 6502-eh-basic
./build/applications/MOS6502/eh-basic/6502-eh-basic

cmake --build build --target 6502-wozmon
./build/applications/MOS6502/Wozmon/6502-wozmon

cmake --build build --target 8080-cpm
./build/applications/I8080/CP-M/8080-cpm
```

I/O support:

- **MOS6502** — memory-mapped I/O through `IO_Device`.
- **Intel 8080** — separate 256-byte I/O bus
  (`SetDataBusInstance(Bus<WORD>*)`) for `IN`/`OUT`.
- **Intel 8086** — optional port device
  (`SetDataBusInstance(IO_Device<WORD>*)`) for `IN`/`OUT`.

The applications demonstrate TTY, keyboard and disk glue for their respective
machines.

## Testing

- **Unit tests** (`tests/unit`, CTest label `unit`) — helpers, status flags,
  generated tables, `Bus`/`Memory`, codegen checks.
- **ISA functional tests** (`tests/MOS6502`, `tests/I8080`, `tests/I8086`,
  label `functional;isa;<cpu>`) — instruction semantics and cycle checks.
- **External conformance**:
  - Klaus 6502 functional test (`klaus6502`);
  - CP/M `8080PRE` / optional long `8080EX1`
    (`i8080-cpm-pre`, `i8080-cpm-ex1`);
  - SingleStepTests/8086 `v2_minimal/core` (`i8086-moo-core`).
- **Program-level tests** — the small 6502 assembly programs (CRC, memcpy,
  multiply) in `tests/MOS6502/asm`.

Generated opcode files are checked by `mos6502-codegen-check`,
`i8080-codegen-check` and `i8086-codegen-check`. Do not edit generated headers
by hand.

## Design Principles

- **Accuracy first** — documented cycles, flags and interrupt behavior.
- **Independent conformance** — external CPU test suites where available.
- **Data-driven opcodes** — CSV is the source of truth; generators produce
  enums, dispatch tables, metadata, documentation and test-side cycle tables.
- **Explicit boundaries** — CPU cores do not own memory or devices.

## Roadmap

Short term:

- Improve the internals/documentation and keep the three cores aligned.
- Continue expanding 8086 flag/interrupt tests.
- Continue reducing duplicated instruction test code.

Medium term:

- Debugger primitives: breakpoints, watchpoints, execution controller.
- Optional Z80 implementation (currently disabled scaffolding).
- Save states / deterministic replay.

Long term:

- Graphical debugger / UI.
- Additional architectures.
- Host integrations beyond the console applications.

## Current Limitations

- No graphical debugger or UI; only `Step()`/`Run()` APIs and console tools.
- MOS6502: documented opcodes only; IRQ/NMI are serviced at instruction
  boundaries; no RDY line or undocumented opcodes.
- Intel 8086: prefetch queue and cycle-exact `tin_cycle` behavior are not
  modeled; interrupt response timing is approximate; a few undefined-flag
  details are not modeled.
- Intel 8080: all slots are mapped, including undocumented NOPs and aliases.
- Z80: scaffolding only; disabled unless `-DRESIM_ENABLE_Z80=ON`.
- No snapshot/restore API; `Compute` copy/move is deleted.
- No cycle-budget `Run()`; hosts that need execution slices should call
  `Step()` in a loop.

## Documentation

- [`docs/cpu-internals.md`](docs/cpu-internals.md) — CPU/bus/codegen/test
  architecture and the `Step`/`Run` contract.
- `chips/<CPU>/INSTRUCTIONS_Main.MD` — generated instruction tables.
- `tools/opcodes/README.md` — CSV columns and generator usage.

## Git Hooks

The repository includes optional Git hooks in `.githooks/`:

- **pre-commit** — Debug build + reduced CTest run on every commit (excludes
  `moo`, `klaus`, `cpm` and `long`);
- **post-commit** — full Release run for direct commits on `dev`;
- **post-merge** — full Release run after merging into `dev`.

The full run builds Release with `RESIM_ENABLE_LONG_TESTS=ON` and executes the
entire CTest suite, including `8080EX1` and the SingleStepTests/8086 MOO
corpus.

Install them once per clone:

```bash
./tools/install_git_hooks.sh
```

Skip the hooks for one command when needed:

```bash
RESIM_SKIP_HOOKS=1 git commit -m "..."
RESIM_SKIP_HOOKS=1 git merge ...
```

The hook build directories are `out/build/hooks-debug` and
`out/build/hooks-release`.

CI mirrors the same split: a quick Debug job runs on merge requests, while the
default branch/schedule runs the full Release suite. Local hooks and CI are
independent — a merge performed on the Git server cannot run local hooks.

## License

ReSim is distributed under the GNU General Public License v3.0. See
[`LICENSE`](LICENSE). Test ROMs and third-party conformance programs may carry
their own licenses; see the `README.md` next to each test asset.

## Contributing

Contributions are welcome: new CPU architectures, emulator improvements,
tests, documentation and performance work. Please keep generated files in
sync with their CSV sources and run the full CTest suite before submitting.

## Acknowledgments

The project was originally inspired by DavePoo's 6502 emulator and has since
grown into an independent implementation with:

- a shared execution/bus/test framework;
- cycle and flag conformance tests for three CPUs;
- data-driven opcode tables and generated documentation;
- external conformance suites (Klaus, CP/M, SingleStepTests/8086).
