#pragma once

#include "I8086.h"

// Port I/O. The optional IO_Device<WORD> is attached with SetDataBusInstance().
// With no device, IN yields 0xFF per byte and OUT is a no-op. Word forms use
// two consecutive byte ports, low port first. No flags are affected.

// IN AL, imm8
void I8086_IN_AL_Ib(BYTE, I8086 &cpu) {
    cpu.AL = cpu.ReadPort(cpu.Fetch<BYTE>());
}

// IN AX, imm8
void I8086_IN_AX_Ib(BYTE, I8086 &cpu) {
    cpu.AX = cpu.ReadPortWord(cpu.Fetch<BYTE>());
}

// IN AL, DX
void I8086_IN_AL_DX(BYTE, I8086 &cpu) {
    cpu.AL = cpu.ReadPort(cpu.DX);
}

// IN AX, DX
void I8086_IN_AX_DX(BYTE, I8086 &cpu) {
    cpu.AX = cpu.ReadPortWord(cpu.DX);
}

// OUT imm8, AL
void I8086_OUT_Ib_AL(BYTE, I8086 &cpu) {
    cpu.WritePort(cpu.Fetch<BYTE>(), cpu.AL);
}

// OUT imm8, AX
void I8086_OUT_Ib_AX(BYTE, I8086 &cpu) {
    cpu.WritePortWord(cpu.Fetch<BYTE>(), cpu.AX);
}

// OUT DX, AL
void I8086_OUT_DX_AL(BYTE, I8086 &cpu) {
    cpu.WritePort(cpu.DX, cpu.AL);
}

// OUT DX, AX
void I8086_OUT_DX_AX(BYTE, I8086 &cpu) {
    cpu.WritePortWord(cpu.DX, cpu.AX);
}
