# CP/M 8080 conformance programs

These are freely distributable CP/M test programs used by the I8080 test
suite. The runner (`cpm_runner.cpp`) implements a tiny CP/M 2.2 BDOS host and
executes a `.COM` image from `0x0100`.

## Included programs

| File | Purpose | License |
|---|---|---|
| `8080PRE.COM` + `8080PRE.MAC` | Preliminary 8080 tests by Frank D. Cringle, 8080 port by Ian Bartholomew | GPL-2.0-or-later |
| `8080EX1.COM` + `8080EX1.MAC` | Full CRC-based 8080 instruction exerciser by Frank D. Cringle, 8080 port by Ian Bartholomew | GPL-2.0-or-later |

`8080PRE.COM` is self-checking: it prints `8080 Preliminary tests complete`
only after all preliminary tests pass.

`8080EX1.COM` is the full exerciser. It prints one `OK` line per test section
and finishes with `Tests complete`; a failure prints `ERROR` together with the
expected/found CRC. The program contains its own CRC oracle, so the test does
not compare against a captured golden log.

## Why these two

`CPUTEST.COM` (© 1981 Supersoft Associates) and `TEST.COM` (© 1980 Microcosm
Associates) are **not** included: they are proprietary and do not grant
redistribution rights.

`8080EXM.COM` from `GunshipPenguin/lib8080` is not used either. It exercises the
same CPU, but its exact source is not shipped with that repository. `8080EX1`
comes with an assembler source that upstream verifies to reproduce the binary.

## Provenance

- Original exerciser: <http://www.idb.me.uk/sunhillow/8080.html>
- ASL-ready fork and binary: <https://github.com/begoon/8080ex1>
- The upstream fork verifies that `8080EX1.MAC` assembled with `asl` reproduces
  `master/8080EX1.COM`.

SHA-256:

```text
5a695ced4ec7fdda3a18436bccf0b51891d7963a14a607dcde081875e3719f72  8080EX1.COM
4ac5035329e8d7d8e3f52fe65e12ffdffb33dd93faa81d328b66a5fadda750a0  8080EX1.MAC
18eb3c79cba42c0718f160be6a1853cb64cdce7aa47d65780189a57bdd98c4e0  8080PRE.COM
5bd5ba6ae35cd47f4cccb823475c2a59fdebca33179688199c0b45c507b592e0  8080PRE.MAC
```

## License

The `.MAC` files carry the original GPL-2.0-or-later notice:

> Copyright (C) 1994 Frank D. Cringle
>
> This program is free software; you can redistribute it and/or modify it
> under the terms of the GNU General Public License as published by the Free
> Software Foundation; either version 2 of the License, or (at your option)
> any later version.

The 8080 modifications are by Ian Bartholomew (2009). ReSim as a whole is
distributed under GPL-3.0-or-later (`/LICENSE`); the "or later" option makes
that combination valid. Keep the original notices in the `.MAC` files.

## Running

Default tests include `8080PRE` only (it is very fast):

```bash
ctest -R i8080-cpm
```

The full exerciser takes about 2.9 billion instructions (~20 s in a Release
build, much longer in Debug). It is registered only when long tests are
enabled:

```bash
cmake -S . -B build -DRESIM_BUILD_TESTING=ON -DRESIM_ENABLE_LONG_TESTS=ON
cmake --build build
ctest --test-dir build -R i8080-cpm -V
```

Manual run:

```bash
./i8080-cpm-runner tests/I8080/cpm/8080EX1.COM
```

## Benchmarking

`--stats` prints instruction/cycle counts, wall time, emulated MIPS and the
guest CPI/IPC to stderr:

```bash
./i8080-cpm-runner --stats 8080PRE.COM
./i8080-cpm-runner --stats 8080EX1.COM
```

`--histogram` additionally collects dynamic opcode and category counts. It
adds instrumentation overhead, so use `--stats` alone for throughput numbers.

```bash
./i8080-cpm-runner --histogram 8080EX1.COM
```

Guest CPI/IPC describes the 8080 program (emulated cycles per instruction), not
the host CPU. Host IPC needs hardware performance counters (`perf stat -e
cycles,instructions`) and is not estimated by the runner.

## Rebuilding the binaries

`8080EX1` needs the ASL assembler and `p2bin`:

```bash
asl 8080EX1.MAC
p2bin -r 0x-0x 8080EX1.p
cmp 8080EX1.bin 8080EX1.COM
```

`8080PRE.MAC` is the original M80-format source; it is kept as the
corresponding source for the shipped `8080PRE.COM`.
