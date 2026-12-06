#pragma once

#include "I8086.h"

void I8086_LEA_Gv_M(BYTE, I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);
    const InstructionData instructionData = cpu.GetInstructionDataNoFetch<WORD>(OperandSize::WORD,
                                                                                InstructionDirection::Reg_MemReg,
                                                                                modReg);
    const DWORD effectiveAddress = instructionData.rightOp.operand.mem;

    // LEA returns the 16-bit offset only. Subtract the base of the segment that
    // was actually used for the effective address (SS for BP, or an override).
    const WORD offsetAddress = effectiveAddress - (*cpu.GetModRegSegment(modReg) << 4);
    instructionData.leftOp.set(cpu, offsetAddress);
}

void I8086_LES_Gv_Mp(BYTE, I8086 &cpu) {
    const InstructionData instructionData = cpu.GetInstructionData<WORD>(OperandSize::WORD,
                                                                          InstructionDirection::Reg_MemReg);
    const DWORD effectiveAddress = instructionData.rightOp.operand.mem;

    // Far pointer in memory: offset at [EA], segment at [EA+2]
    const WORD offset = cpu.Read<WORD>(effectiveAddress);
    const WORD segment = cpu.Read<WORD>(effectiveAddress + 2);
    instructionData.leftOp.set(cpu, offset);
    cpu.ES = segment;
}

void I8086_LDS_Gv_Mp(BYTE, I8086 &cpu) {
    const InstructionData instructionData = cpu.GetInstructionData<WORD>(OperandSize::WORD,
                                                                          InstructionDirection::Reg_MemReg);
    const DWORD effectiveAddress = instructionData.rightOp.operand.mem;

    // Far pointer in memory: offset at [EA], segment at [EA+2]
    const WORD offset = cpu.Read<WORD>(effectiveAddress);
    const WORD segment = cpu.Read<WORD>(effectiveAddress + 2);
    instructionData.leftOp.set(cpu, offset);
    cpu.DS = segment;
}
