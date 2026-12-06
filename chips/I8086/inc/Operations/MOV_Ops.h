#pragma once

#include "I8086.h"
#include "Adressing.h"

// MOV never affects the flags on the 8086
template<typename T>
void PerformMOV(I8086 &, InstructionResult<T> &result) {
    result.leftOp.after = result.rightOp.before;
    result.rightOp.after = result.leftOp.before;
}

template<typename T>
void I8086_EGx_EGx_MOV(I8086 &cpu, const InstructionDirection direction = InstructionDirection::MemReg_Reg) {
    I8086_EGx_EGx<T>(cpu, &PerformMOV, direction, RightToLeft);
}

//  Mem8 <-- Reg8
void I8086_MOV_Eb_Gb(BYTE, I8086 &cpu) {
    I8086_EGx_EGx_MOV<BYTE>(cpu);
}

//  Mem16 <-- Reg16
void I8086_MOV_Ev_Gv(BYTE, I8086 &cpu) {
    I8086_EGx_EGx_MOV<WORD>(cpu);
}

//  Reg8 <-- Reg8/Mem8
void I8086_MOV_Gb_Eb(BYTE, I8086 &cpu) {
    I8086_EGx_EGx_MOV<BYTE>(cpu, InstructionDirection::Reg_MemReg);
}

//  Reg16 <-- Reg16/Mem16
void I8086_MOV_Gv_Ev(BYTE, I8086 &cpu) {
    I8086_EGx_EGx_MOV<WORD>(cpu, InstructionDirection::Reg_MemReg);
}

//  SReg16 <-- Mem16
void I8086_MOV_Sw_Ew(BYTE, I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);
    const InstructionData instructionData = cpu.GetInstructionDataNoFetch<WORD>(OperandSize::WORD,
                                                                                InstructionDirection::Reg_MemReg,
                                                                                modReg);
    // 8E /1 (MOV CS, r/m16) is invalid on the 8086: CS cannot be written.
    // Still consume the ModRM byte (and any displacement) above, then do nothing.
    if (modReg.reg == 1)
        return;

    WORD *sRegPtr = cpu.GetSRegWordPtr(modReg.reg);
    *sRegPtr = instructionData.rightOp.get(cpu);
}

//  Mem16 <-- SReg16
void I8086_MOV_Ew_Sw(BYTE, I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);
    const InstructionData instructionData = cpu.GetInstructionDataNoFetch<WORD>(OperandSize::WORD,
                                                                                InstructionDirection::MemReg_Reg,
                                                                                modReg);
    WORD *sRegPtr = cpu.GetSRegWordPtr(modReg.reg);
    instructionData.leftOp.set(cpu, *sRegPtr);
}

template<typename T>
void I8086_MOVSX(I8086 &cpu) {
    const DWORD srcAddress = EFFECTIVE_ADDRESS(cpu.SI, *cpu.currentSegment);
    const DWORD dstAddress = EFFECTIVE_ADDRESS(cpu.DI, cpu.ES);

    const T data = cpu.Read<T>(srcAddress);
    cpu.Write<T>(dstAddress, data);

    const int8_t bias = sizeof(T) * (cpu.Status.D == 0 ? 1 : -1);
    cpu.SI += bias;
    cpu.DI += bias;
}

//  Mem8 <-- Mem8
void I8086_MOVSB(BYTE, I8086 &cpu) {
    I8086_MOVSX<BYTE>(cpu);
}

//  Mem16 <-- Mem16
void I8086_MOVSW(BYTE, I8086 &cpu) {
    I8086_MOVSX<WORD>(cpu);
}
