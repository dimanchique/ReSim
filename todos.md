# TODOs:
- [ ] clang-format & pylint
- [ ] + pre-commit on CI?
- [ ] deal with CMakePresets
- [x] add 'applications' build target
- [x] maybe CP/M for 8080
- [x] check for wozmon differences from original code; try to bring it to an original state and compile again
- [ ] check for eh-basic differences from original code; try to bring it to an original state and compile again
- [ ] check for cp-m differences from original code; try to bring it to an original state and compile again
- [x] leave short READ.ME for each app in applications

# Next level applications:
- Apple2 Monitor https://github.com/palazzol/kcmon
- Microsoft Basic https://github.com/mike42/BASIC-M6502 on top of the Apple 2 monitor

# Sphinx structure:
```
docs/
├── conf.py
├── index.rst
│
├── overview/
│   ├── index.rst              # project intro, status badges
│   ├── getting_started.rst    # building, running, first example
│   └── design_philosophy.rst  # accuracy-first, cycle-counting, test-driven
│
├── architecture/
│   ├── index.rst
│   ├── core_framework.rst     # Compute<> base, Bus, Memory, IO_Device
│   ├── chip_lifecycle.rst     # Reset → Step → Run → Stop
│   ├── instruction_decoding.rst # opcode table pattern, dispatch
│   └── code_generation.rst    # tools/code_gen.py + tools/gen_mos6502.py pipelines
│
├── chips/
│   ├── index.rst              # overview table, common patterns
│   │
│   ├── mos6502/
│   │   ├── index.rst
│   │   ├── architecture.rst   # 6502-specific: registers, flags, memory map
│   │   ├── addressing_modes.rst
│   │   ├── instructions.rst   # grouped instruction reference
│   │   └── interrupts.rst
│   │
│   ├── i8086/
│   │   ├── index.rst
│   │   ├── architecture.rst   # segmentation, general/segment registers
│   │   ├── instruction_format.rst # prefix bytes, ModRM, SIB
│   │   ├── addressing_modes.rst
│   │   ├── instructions.rst
│   │   └── interrupts.rst
│   │
│   ├── i8080/
│   │   └── ... (mirror pattern)
│   │
│   └── z80/
│       └── ... (mirror pattern)
│
├── guides/
│   ├── index.rst
│   ├── adding_a_chip.rst      # steps to implement a new CPU
│   ├── adding_an_instruction.rst # mark → codegen → handler → test
│   ├── testing.rst            # how tests are structured, gtest usage
│   └── applications.rst       # running programs (Basic, Wozmon)
│
└── reference/
├── index.rst
├── glossary.rst
└── resources.rst          # datasheets, further reading
```
