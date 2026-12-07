#pragma once

#include "I8086.h"

void I8086_LEA_Gv_M(BYTE, I8086 &cpu) {
    const BYTE modByte = cpu.FetchModRM();
    const ModRegByte modReg = ModRegByte(modByte);
    const InstructionData instructionData = cpu.GetInstructionDataNoFetch<WORD>(OperandSize::WORD,
                                                                                InstructionDirection::Reg_MemReg,
                                                                                modReg);
    // LEA returns the 16-bit offset only; the address already carries it.
    instructionData.leftOp.set(cpu, instructionData.rightOp.operand.mem.offset);
}

void I8086_LES_Gv_Mp(BYTE, I8086 &cpu) {
    const InstructionData instructionData = cpu.GetInstructionData<WORD>(OperandSize::WORD,
                                                                          InstructionDirection::Reg_MemReg);
    const I8086_MemoryAddress effectiveAddress = instructionData.rightOp.operand.mem;

    // Far pointer in memory: offset at [EA], segment at [EA+2]. Each word is
    // fetched with 16-bit offset wrapping like any other memory operand.
    const WORD offset = cpu.ReadSegmented<WORD>(effectiveAddress.offset, effectiveAddress.segment);
    const WORD segment = cpu.ReadSegmented<WORD>(static_cast<WORD>(effectiveAddress.offset + 2),
                                                 effectiveAddress.segment);
    instructionData.leftOp.set(cpu, offset);
    cpu.ES = segment;
}

void I8086_LDS_Gv_Mp(BYTE, I8086 &cpu) {
    const InstructionData instructionData = cpu.GetInstructionData<WORD>(OperandSize::WORD,
                                                                          InstructionDirection::Reg_MemReg);
    const I8086_MemoryAddress effectiveAddress = instructionData.rightOp.operand.mem;

    // Far pointer in memory: offset at [EA], segment at [EA+2]. Each word is
    // fetched with 16-bit offset wrapping like any other memory operand.
    const WORD offset = cpu.ReadSegmented<WORD>(effectiveAddress.offset, effectiveAddress.segment);
    const WORD segment = cpu.ReadSegmented<WORD>(static_cast<WORD>(effectiveAddress.offset + 2),
                                                 effectiveAddress.segment);
    instructionData.leftOp.set(cpu, offset);
    cpu.DS = segment;
}
