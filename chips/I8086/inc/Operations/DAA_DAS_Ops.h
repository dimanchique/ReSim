#pragma once

// Intel pseudocode (both instructions):
//   old_AL = AL; old_CF = CF; CF = 0;
//   if ((AL & 0x0F) > 9 || AF) { AL += / -= 6; CF = old_CF or carry/borrow; AF = 1; }
//   else AF = 0;
//   if (old_AL > 0x99 || old_CF) { AL += / -= 0x60; CF = 1; }
// The high-nibble test must use the *original* AL: testing the adjusted AL
// (or the fixed 0x9F threshold) loses the carry of the first adjustment and
// turns values such as DAA of 0xFA into 0x00/C=0 instead of 0x60/C=1.

void I8086_DAA(BYTE, I8086 &cpu) {
    const BYTE oldAL = cpu.AL;
    const bool oldCF = cpu.Status.C;

    cpu.Status.C = 0;
    if ((oldAL & 0x0F) > 9 || cpu.Status.A) {
        const BYTE adjusted = cpu.AL + 6;
        cpu.Status.C = oldCF || (adjusted < cpu.AL);
        cpu.AL = adjusted;
        cpu.Status.A = 1;
    } else {
        cpu.Status.A = 0;
    }

    if (oldAL > 0x99 || oldCF) {
        cpu.AL += 0x60;
        cpu.Status.C = 1;
    }

    cpu.Status.UpdateStatusByValue(cpu.AL, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
}

void I8086_DAS(BYTE, I8086 &cpu) {
    const BYTE oldAL = cpu.AL;
    const bool oldCF = cpu.Status.C;

    cpu.Status.C = 0;
    if ((oldAL & 0x0F) > 9 || cpu.Status.A) {
        const BYTE adjusted = cpu.AL - 6;
        cpu.Status.C = oldCF || (adjusted > cpu.AL);
        cpu.AL = adjusted;
        cpu.Status.A = 1;
    } else {
        cpu.Status.A = 0;
    }

    if (oldAL > 0x99 || oldCF) {
        cpu.AL -= 0x60;
        cpu.Status.C = 1;
    }

    cpu.Status.UpdateStatusByValue(cpu.AL, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
}
