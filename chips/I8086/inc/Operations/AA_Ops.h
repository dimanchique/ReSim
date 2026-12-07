#pragma once

#include "I8086.h"
#include "INT_Ops.h"

void I8086_AAA(BYTE, I8086 &cpu) {
    if ((cpu.AL & 0x0F) > 9 || cpu.Status.A) {
        cpu.AL += 6;
        cpu.AH += 1;
        cpu.Status.C = 1;
        cpu.Status.A = 1;
    } else {
        cpu.Status.C = 0;
        cpu.Status.A = 0;
    }
    cpu.AL = cpu.AL & 0x0F;
}

void I8086_AAS(BYTE, I8086 &cpu) {
    if ((cpu.AL & 0x0F) > 9 || cpu.Status.A) {
        cpu.AL -= 6;
        cpu.AH -= 1;
        cpu.Status.C = 1;
        cpu.Status.A = 1;
    } else {
        cpu.Status.C = 0;
        cpu.Status.A = 0;
    }
    cpu.AL = cpu.AL & 0x0F;
}

// AAM/AAD are two-byte instructions: the encoded imm8 is the divisor /
// multiplier. The traditional value 10 is just the byte assemblers emit, not
// a constant baked into the handler. Consuming the byte is also what keeps PC
// aligned for the following instruction.
void I8086_AAM(BYTE, I8086 &cpu) {
    const BYTE divisor = cpu.Fetch<BYTE>();
    // AAM 0 is a divide error on the 8086, exactly like a zero divisor for DIV.
    if (divisor == 0) {
        // The failed decimal division leaves the flags from a zero quotient
        // (S=0, Z=1, P=1) and clears the arithmetic flags before #DE.
        cpu.Status.C = 0;
        cpu.Status.A = 0;
        cpu.Status.O = 0;
        cpu.Status.UpdateStatusByValue(static_cast<BYTE>(0),
                                       I8086_Status_S | I8086_Status_Z | I8086_Status_P);
        I8086_Interrupt(cpu, 0);
        return;
    }

    cpu.AH = cpu.AL / divisor;
    cpu.AL = cpu.AL % divisor;

    cpu.Status.UpdateStatusByValue(cpu.AL, I8086_Status_P | I8086_Status_Z | I8086_Status_S);
}

void I8086_AAD(BYTE, I8086 &cpu) {
    const BYTE multiplier = cpu.Fetch<BYTE>();

    cpu.AL = cpu.AL + (cpu.AH * multiplier);
    cpu.AH = 0;

    cpu.Status.UpdateStatusByValue(cpu.AL, I8086_Status_P | I8086_Status_Z | I8086_Status_S);
}
