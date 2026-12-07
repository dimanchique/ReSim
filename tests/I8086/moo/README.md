# SingleStepTests/8086 conformance corpus

`core/` contains the `v2_minimal/core` set from
[SingleStepTests/8086](https://github.com/SingleStepTests/8086), a
hardware-generated instruction-by-instruction test suite produced by Daniel
Balsom from an Intel P80C86A-2.

- Upstream: https://github.com/SingleStepTests/8086
- License: MIT (see `mooreader.h` for the parser license)
- Format: MOO 1.2, one gzip file per opcode / group extension
- Coverage: all defined opcodes except `HLT` and `WAIT`, plus the 8086's
  documented aliases and undocumented forms exercised by the minimal set.

The files are committed gzip-compressed. `extract_moo.py` decompresses them
into the build tree so the runner does not need a zlib dependency.

`moo_test.cpp` loads the initial registers and RAM, executes until the recorded
final `CS:IP`, and compares every defined register plus every final RAM byte.
The instruction queue and per-cycle bus activity are intentionally ignored;
this corpus is used as a final-state conformance test. FLAGS pushed by a
divide-error exception are not compared because they are architecturally
undefined (the MOO `EXCP` chunk identifies their address).

Source of the parser: https://github.com/dbalsom/moo (MIT), `cpp/mooreader.h`.
