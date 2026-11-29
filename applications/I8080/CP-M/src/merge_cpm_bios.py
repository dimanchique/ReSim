#!/usr/bin/env python3
"""Combine CPM22.ASM (CCP+BDOS) and CBIOS.ASM into cpm22_bios.asm.

CPM22.ASM (Clark Calkins' 1981 reconstruction) is used verbatim up to its
fake BIOS jump table. CBIOS.ASM is a complete, hand-maintained BIOS source
for ReSim: MSIZE, the real jump vector, console drivers, disk drivers that
talk to the emulator ports and the scratch data area.

The only transformation is uppercasing CBIOS.ASM, so that labels and equates
match the uppercase CPM22.ASM. There are no line-number based patches: any
edit to CBIOS.ASM is picked up by simply re-running this script and build.sh.
"""

from pathlib import Path

SRC = Path(__file__).resolve().parent


def main() -> None:
    cpm_lines = (SRC / "CPM22.ASM").read_text().splitlines(keepends=True)
    cbios_lines = (SRC / "CBIOS.ASM").read_text().splitlines(keepends=True)

    # The original ends with a fake BIOS jump table. Everything before the
    # four-line banner around its header is the CCP/BDOS code we want to keep.
    cut = None
    for i, line in enumerate(cpm_lines):
        if "B I O S   J U M P   T A B L E" in line:
            cut = i - 2
            break
    if cut is None:
        raise SystemExit("CPM22.ASM: BIOS jump table marker not found")

    # CPM22.ASM assumes a boot ROM; ReSim needs a cold-start vector in low
    # memory. Insert it just before the ORG that places the CCP in high RAM.
    boot_vector = [
        "; Boot vector at address 0 - jump to BIOS cold boot\n",
        "\tORG\t0\n",
        "\tJMP\t((MEM-7)*1024) + 1600h\t;jump to BIOS entry 0 (BOOT)\n",
        "\tDB\t0\t\t\t;IOBYTE at address 3\n",
        "\tDB\t0\t\t\t;CDISK at address 4\n",
        "; Address 5-7 reserved for JMP BDOS (set by GOCPM at runtime)\n",
        ";\n",
        "; System code starts at CBASE\n",
    ]
    org_idx = None
    for i, line in enumerate(cpm_lines[:cut]):
        if "ORG" in line and "(MEM-7)*1024" in line:
            org_idx = i
            break
    if org_idx is None:
        raise SystemExit("CPM22.ASM: CCP origin not found")

    cpm_part = cpm_lines[:org_idx] + boot_vector + cpm_lines[org_idx:cut]

    out = SRC / "cpm22_bios.asm"
    out.write_text("".join(cpm_part) +
                   "".join(line.upper() for line in cbios_lines))

    print(f"Created: {out}")
    print(f"  CPM22.ASM lines: {cut}")
    print(f"  CBIOS.ASM lines: {len(cbios_lines)}")


if __name__ == "__main__":
    main()
