# ReSim - Retro Computing Simulator

## Project Overview

**ReSim** is a high-performance emulation framework for classic microprocessor units.

| Processor | Completion                                                 | Status |
|-----------|------------------------------------------------------------|--------|
| **MOS6502** | ![100%](https://progress-bar.xyz/100?style=flat&width=200) | Completed (documented opcodes) |
| **Intel 8080** | ![100%](https://progress-bar.xyz/100?style=flat&width=200) | Completed |
| **Intel 8086** | ![91%](https://progress-bar.xyz/91?style=flat&width=200)   | In Progress |
| **Z80** | ![0%](https://progress-bar.xyz/0?style=flat&width=200)     | Scaffolding |

## Prerequisites
- C++17 compatible compiler (GCC, Clang, or MSVC)
- Python 3 (CPU opcodes table generation on project setup phase)
- CMake 3.22+
- Google Test (for testing purposes)

## Building from Source
```bash
git clone https://github.com/dimanchique/ReSim.git
cd ReSim
mkdir build && cd build
cmake ..
make
```

If you want to build tests, you can build using this:
```bash
cmake .. -DRESIM_BUILD_TESTING=ON
```
Tests are built as separate executables:
- `tests/MOS6502/mos6502-test`
- `tests/I8080/i8080-test`
- `tests/I8086/i8086-test`
- `tests/unit/resim-unit-tests`

For example:
```bash
cd build/tests/MOS6502/
./mos6502-test
```

## Architecture
### Core Components
```
ReSim/
├── base/inc         # Shared infrastructure
│   ├── memory.h     # Memory management
│   ├── bus.h        # Bus and I/O system
│   ├── io_device.h  # I/O device interface
│   └── compute.h    # Base CPU interface
│
├── chips/           # CPU implementations
│   ├── MOS6502/     # 6502 processor core
│   ├── I8080/       # 8080/Z80 processor core  
│   ├── I8086/       # 8086 processor core
│   └── Z80/         # Z80 processor core
│
├── core/            # macro, functional libraries and types
│
└── tests/           # Test suites
```

## Example Usage
```cpp
// Sample code demonstrating ReSim integration
#include "MOS6502.h"

MOS6502 cpu;
Memory<WORD> ram(64 * 1024);        // create 64KB RAM
Bus<WORD> bus{};

// Prepare infrastructure
ram.Reset();                        // clear ram
cpu.Reset();                        // reset CPU to its default state
bus.Attach(&ram, 0x0000, 0xFFFF);   // attach ram to bus and map ram to address space
cpu.SetBusInstance(&bus);           // set cpu bus instance

// Load and execute program
cpu.LoadROM("program.bin", ram);    // load binary into ram
U32 cycles = cpu.Run();             // let CPU go

// Inspect results
printf("Program completed in %u cycles\n", cycles);
printf("Final state: A=0x%02X, PC=0x%04X\n", cpu.A, cpu.PC);
```

`Run()` throttles the CPU to its default clock (1 MHz for MOS6502, 2 MHz for
I8080, 5 MHz for I8086). Use `SetClockHz()` to override it, or `RunUnpaced()`
to run as fast as possible in tests and fast-forward scenarios.

## Demos and I/O Support
You can find examples in `applications`. It contains EhBasic 2.22 and Wozmon programs that are located in `applications/MOS6502`.
Both have assembled binaries and sources.
Refer to them as examples for implementing TTY/Keyboard in your own integration. Or you can just have fun using Basic in emulator.
Each application contains it's own readme with additional details and usage information.

> For now only Memory Mapped I/O is implemented. Direct port I/O planned for future.

```bash
mkdir build
cd build
cmake ..
make 6502-basic
```
After building and launching `build/applications/MOS6502/basic/6502-basic` you will get EhBasic initial prompt `"6502 EhBASIC [C]old/[W]arm ?"`.
You can learn EhBasic [here](http://retro.hansotten.nl/6502-sbc/lee-davison-web-site/enhanced-6502-basic/ehbasic-language-reference/). 

Wozmon printing memory content:
```bash
./6502-wozmon 
Wozmon ready.

\
8000.8016

8000: D8 58 A0 7F 8C 12 D0 A9
8008: A7 8D 11 D0 8D 13 D0 C9
8010: DF F0 13 C9 9B F0 03
```

## Principles

### Comprehensive Testing
- **Unit tests** (`tests/unit`, CTest label `unit`) for pure helpers: byte/word manipulation, status flags, generated opcode tables, `Bus`/`Memory` with fake devices
- **ISA functional tests** (CTest label `functional;isa;<cpu>`) — CPU-driven instruction conformance with cycle checks
- **Program-level functional tests** — the `.s`/`.bin` assembly programs (CRC, memcpy, multiply)
- **Continuous Validation**: CI testing every merge-request for regression prevention

### Developer Friendly
- **Clean Architecture**: Consistent instruction decoding patterns
- **Extensible Design**: Easy to add new CPU architectures

### Design Philosophy
- Accuracy First: Prioritize cycle accuracy over convenience
- Performance Focus: Optimize for execution speed
- Consistency: Uniform patterns across all CPU implementations

## Roadmap & Future Plans
### Short Term
- Complete Intel 8086 instruction set
- Improved documentation

### Medium Term
- Z80 implementation
- Simple BIOS framework
- Enhanced debugging capabilities

### Long Term Vision
- Graphical debugger interface
- Additional architectures (68000, 8051, etc.)
- Plugin system for custom peripherals

## Current Limitations
- Debugging Tools: Basic execution tracing, no graphical debugger
- MOS6502: documented opcodes only; IRQ/NMI are serviced at instruction boundaries rather than cycle-exactly; no RDY line or undocumented opcodes
- Intel 8086: INT/IRET are trap stubs; there is no full interrupt controller yet
- Z80: scaffolding only, not a usable core

> Despite limitations, ReSim excels at running and testing assembly programs, making it ideal for education, prototyping, and low-level software development.

## Contributing
We welcome contributions from the community! Whether you're interested in:
- Adding new CPU architectures
- Improving existing emulators
- Writing tests and documentation
- Enhancing performance

## Acknowledgments
This project was originally inspired by DavePoo's 6502 Emulator but has evolved into a completely independent implementation with:
- Novel Architecture: Custom instruction decoding and execution flow 
- Enhanced Accuracy: Improved cycle counting and timing
- Multi-CPU Support: Consistent framework across different architectures
- Comprehensive Testing: Extensive test suites for validation
