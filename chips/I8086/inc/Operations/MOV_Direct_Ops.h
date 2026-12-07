#pragma once

#include "I8086.h"

template<typename T>
FORCE_INLINE void I8086_MOV_Ax_0x(I8086 &cpu, T &targetRegister, InstructionDirection direction) {
    const WORD directAddress = cpu.Fetch<WORD>();

    if (direction == InstructionDirection::MemReg_Reg)
        targetRegister = cpu.ReadSegmented<T>(directAddress, cpu.GetSegmentValue(cpu.currentSegment));
    else
        cpu.WriteSegmented<T>(directAddress, cpu.GetSegmentValue(cpu.currentSegment), targetRegister);
}

void I8086_MOV_AL_Ob(BYTE, I8086 &cpu) {
    I8086_MOV_Ax_0x(cpu, cpu.AL, InstructionDirection::MemReg_Reg);
}

void I8086_MOV_AX_Ov(BYTE, I8086 &cpu) {
    I8086_MOV_Ax_0x(cpu, cpu.AX, InstructionDirection::MemReg_Reg);
}

void I8086_MOV_Ob_AL(BYTE, I8086 &cpu) {
    I8086_MOV_Ax_0x(cpu, cpu.AL, InstructionDirection::Reg_MemReg);
}

void I8086_MOV_Ov_AX(BYTE, I8086 &cpu) {
    I8086_MOV_Ax_0x(cpu, cpu.AX, InstructionDirection::Reg_MemReg);
}
