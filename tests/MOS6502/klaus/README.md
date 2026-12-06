# Klaus Dormann 6502 functional test

`6502_functional_test.bin` is the standard functional test binary from:

- https://github.com/Klaus2m5/6502_65C02_functional_tests
- Copyright (C) 2012-2020 Klaus Dormann
- License: GPL-3.0 (the same license as this project)

The binary is loaded at `$0000`, execution starts at `$0400`, and a
successful run reaches the self-loop at `$3469`. Any other self-loop or
decoder stop is a failure.

Run it via CTest:

```bash
ctest --test-dir build -R klaus6502 --output-on-failure
```

or directly:

```bash
cmake --build build --target klaus6502-run
```
