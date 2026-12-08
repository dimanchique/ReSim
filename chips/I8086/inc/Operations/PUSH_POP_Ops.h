#pragma once

#include "I8086.h"

void PUSH_Ev(I8086 &cpu, const ModRegByte &modReg) {
    const InstructionData instructionData = cpu.GetInstructionDataNoFetch<WORD>(OperandSize::WORD,
                                                                                InstructionDirection::MemReg_Reg,
                                                                                modReg);

    // PUSH SP pushes the decremented SP on the 8086, not the original value.
    if (modReg.mod == 0b11 && modReg.rm == 0b100)
        cpu.PushDataToStack(static_cast<WORD>(cpu.SP - 2));
    else
        cpu.PushDataToStack(instructionData.leftOp.get(cpu));
}

void I8086_POP_Ev(BYTE, I8086 &cpu) {
    const InstructionData instructionData = cpu.GetInstructionData<WORD>(OperandSize::WORD,
                                                                         InstructionDirection::MemReg_Imm);

    const WORD operand = cpu.PopDataFromStack();
    instructionData.leftOp.set(cpu, operand);
}

void I8086_PUSHF(BYTE, I8086 &cpu) {
    cpu.PushDataToStack(cpu.Status.Normalized());
}

void I8086_POPF(BYTE, I8086 &cpu) {
    cpu.Status.Value = I8086_Status::Normalize(cpu.PopDataFromStack());
}

FORCE_INLINE void PUSH_Reg(I8086 &cpu, const BYTE regIdx) {
    assert(regIdx <= 7);
    // The 8086 pushes the *decremented* SP for PUSH SP; later x86 CPUs push
    // the original value. PushDataToStack() decrements SP by two, so pass the
    // value SP will hold when the store happens.
    if (regIdx == 4) {
        cpu.PushDataToStack(static_cast<WORD>(cpu.SP - 2));
        return;
    }
    cpu.PushDataToStack(*cpu.GetRegWordPtr(regIdx));
}

FORCE_INLINE void PUSH_SReg(I8086 &cpu, const BYTE regIdx) {
    assert(regIdx <= 3);
    cpu.PushDataToStack(*cpu.GetSRegWordPtr(regIdx));
}

FORCE_INLINE void POP_Reg(I8086 &cpu, const BYTE regIdx) {
    assert(regIdx <= 7);
    *cpu.GetRegWordPtr(regIdx) = cpu.PopDataFromStack();
}

FORCE_INLINE void POP_SReg(I8086 &cpu, const BYTE regIdx) {
    assert(regIdx <= 3);
    *cpu.GetSRegWordPtr(regIdx) = cpu.PopDataFromStack();
}

void I8086_PUSH_Reg(BYTE OpCode, I8086 &cpu) {
    PUSH_Reg(cpu, OpCode - PUSH_AX);
}

void I8086_POP_Reg(BYTE OpCode, I8086 &cpu) {
    POP_Reg(cpu, OpCode - POP_AX);
}

void I8086_PUSH_SReg(BYTE OpCode, I8086 &cpu) {
    PUSH_SReg(cpu, (OpCode - PUSH_ES) / 8);
}

void I8086_PUSH_DS(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_SReg(OpCode, cpu);
}

void I8086_PUSH_CS(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_SReg(OpCode, cpu);
}

void I8086_PUSH_SS(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_SReg(OpCode, cpu);
}

void I8086_PUSH_ES(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_SReg(OpCode, cpu);
}

void I8086_POP_SReg(BYTE OpCode, I8086 &cpu) {
    POP_SReg(cpu, (OpCode - POP_ES) / 8);
}

void I8086_POP_DS(BYTE OpCode, I8086 &cpu) {
    I8086_POP_SReg(OpCode, cpu);
}

void I8086_POP_SS(BYTE OpCode, I8086 &cpu) {
    I8086_POP_SReg(OpCode, cpu);
}

// The 8086 is the only x86 with POP CS (0x0F); on later CPUs 0x0F is the
// two-byte opcode escape.
void I8086_POP_CS(BYTE OpCode, I8086 &cpu) {
    I8086_POP_SReg(OpCode, cpu);
}

void I8086_POP_ES(BYTE OpCode, I8086 &cpu) {
    I8086_POP_SReg(OpCode, cpu);
}

void I8086_PUSH_AX(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_Reg(OpCode, cpu);
}

void I8086_POP_AX(BYTE OpCode, I8086 &cpu) {
    I8086_POP_Reg(OpCode, cpu);
}

void I8086_PUSH_CX(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_Reg(OpCode, cpu);
}

void I8086_POP_CX(BYTE OpCode, I8086 &cpu) {
    I8086_POP_Reg(OpCode, cpu);
}

void I8086_PUSH_DX(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_Reg(OpCode, cpu);
}

void I8086_POP_DX(BYTE OpCode, I8086 &cpu) {
    I8086_POP_Reg(OpCode, cpu);
}

void I8086_PUSH_BX(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_Reg(OpCode, cpu);
}

void I8086_POP_BX(BYTE OpCode, I8086 &cpu) {
    I8086_POP_Reg(OpCode, cpu);
}

void I8086_PUSH_SP(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_Reg(OpCode, cpu);
}

void I8086_POP_SP(BYTE OpCode, I8086 &cpu) {
    I8086_POP_Reg(OpCode, cpu);
}

void I8086_PUSH_BP(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_Reg(OpCode, cpu);
}

void I8086_POP_BP(BYTE OpCode, I8086 &cpu) {
    I8086_POP_Reg(OpCode, cpu);
}

void I8086_PUSH_SI(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_Reg(OpCode, cpu);
}

void I8086_POP_SI(BYTE OpCode, I8086 &cpu) {
    I8086_POP_Reg(OpCode, cpu);
}

void I8086_PUSH_DI(BYTE OpCode, I8086 &cpu) {
    I8086_PUSH_Reg(OpCode, cpu);
}

void I8086_POP_DI(BYTE OpCode, I8086 &cpu) {
    I8086_POP_Reg(OpCode, cpu);
}
