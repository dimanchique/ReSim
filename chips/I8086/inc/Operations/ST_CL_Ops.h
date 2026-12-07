#pragma once

#include "I8086.h"

void I8086_CLC(BYTE, I8086 &cpu) {
    cpu.Status.C = 0;
}

void I8086_STC(BYTE, I8086 &cpu) {
    cpu.Status.C = 1;
}

void I8086_CLI(BYTE, I8086 &cpu) {
    cpu.Status.I = 0;
}

void I8086_CMC(BYTE, I8086 &cpu) {
    cpu.Status.C = !cpu.Status.C;
}

void I8086_STI(BYTE, I8086 &cpu) {
    cpu.Status.I = 1;
    // The 8086 does not recognise INTR until after the instruction following
    // STI. Step() consumes this one-shot inhibit flag.
    cpu.interruptInhibit = true;
}

void I8086_CLD(BYTE, I8086 &cpu) {
    cpu.Status.D = 0;
}

void I8086_STD(BYTE, I8086 &cpu) {
    cpu.Status.D = 1;
}

// Undocumented 8086 SALC: AL = 0xFF when CF=1, otherwise 0x00. No flags change.
void I8086_SALC(BYTE, I8086 &cpu) {
    cpu.AL = cpu.Status.C ? 0xFF : 0x00;
}
