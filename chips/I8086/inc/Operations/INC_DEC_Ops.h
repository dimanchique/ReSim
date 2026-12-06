#pragma once

#include "I8086.h"
#include "I8086_OpCodes_Main.h"

// Memory/Byte Register Inc/Dec GRP4/5

namespace INC_DEC {
    template<typename T>
    using CallbackSignature = T(I8086 &, T);

    template<typename T>
    FORCE_INLINE void INC_DEC(I8086 &cpu, const ModRegByte &modReg, CallbackSignature<T> *callback) {
        InstructionResult<T> instructionResult{};
        const OperandSize opSize = std::is_same_v<T, BYTE> ? OperandSize::BYTE : OperandSize::WORD;
        const InstructionData instructionData = cpu.GetInstructionDataNoFetch<T>(opSize,
                                                                                 InstructionDirection::MemReg_Imm,
                                                                                 modReg);

        // With MemReg_Imm the ModRM.reg field is the group opcode extension and
        // the operand is r/m, so a word register operand (e.g. FF C0 = INC AX)
        // is perfectly valid here. The old RESIM_THROW dated from the time the
        // helper wrongly treated REG as the operand.
        const T operand = instructionData.leftOp.get(cpu);
        T opRes = callback(cpu, operand);
        instructionData.leftOp.set(cpu, opRes);
    }

    FORCE_INLINE void INC_DEC(I8086 &cpu, const BYTE regIdx, CallbackSignature<WORD> *callback) {
        assert(regIdx <= 7);
        WORD *regPtr = cpu.GetRegWordPtr(regIdx);
        *regPtr = callback(cpu, *regPtr);
    }
}

// INC/DEC do not affect CF. OF reports signed overflow, AF reports a carry
// out of bit 3 (INC) / a borrow into bit 3 (DEC). Both use the shared
// (old ^ new) & 0x10 test, which is width-independent for the low nibble.
template<typename T>
static inline void UpdateIncDecStatus(I8086 &cpu, const T oldValue, const T newValue) {
    cpu.Status.UpdateStatusByValue<T>(newValue, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
    cpu.Status.A = ((oldValue ^ newValue) & 0x10) != 0;
}

template<typename T>
T PerformINC(I8086 &cpu, T value) {
    const T cached = value;
    ++value;

    UpdateIncDecStatus(cpu, cached, value);
    const T signBit = static_cast<T>(1u << ((sizeof(T) * 8) - 1));
    cpu.Status.O = cached == static_cast<T>(signBit - 1); // 0x7F->0x80 / 0x7FFF->0x8000
    return value;
}

template<typename T>
T PerformDEC(I8086 &cpu, T value) {
    const T cached = value;
    --value;

    UpdateIncDecStatus(cpu, cached, value);
    const T signBit = static_cast<T>(1u << ((sizeof(T) * 8) - 1));
    cpu.Status.O = cached == signBit; // 0x80->0x7F / 0x8000->0x7FFF
    return value;
}

void INC_GRP4_Eb(I8086 &cpu, const ModRegByte &modReg) {
    INC_DEC::INC_DEC<BYTE>(cpu, modReg, &PerformINC);
}

void DEC_GRP4_Eb(I8086 &cpu, const ModRegByte &modReg) {
    INC_DEC::INC_DEC<BYTE>(cpu, modReg, &PerformDEC);
}

void INC_GRP5_Ev(I8086 &cpu, const ModRegByte &modReg) {
    INC_DEC::INC_DEC<WORD>(cpu, modReg, &PerformINC);
}

void DEC_GRP5_Ev(I8086 &cpu, const ModRegByte &modReg) {
    INC_DEC::INC_DEC<WORD>(cpu, modReg, &PerformDEC);
}

// Word Register Inc/Dec 0x40 + Reg

void I8086_INC_WORD(const BYTE OpCode, I8086 &cpu) {
    INC_DEC::INC_DEC(cpu, OpCode - INC_AX, &PerformINC);
}

void I8086_INC_AX(BYTE OpCode, I8086 &cpu) {
    I8086_INC_WORD(OpCode, cpu);
}

void I8086_INC_CX(BYTE OpCode, I8086 &cpu) {
    I8086_INC_WORD(OpCode, cpu);
}

void I8086_INC_DX(BYTE OpCode, I8086 &cpu) {
    I8086_INC_WORD(OpCode, cpu);
}

void I8086_INC_BX(BYTE OpCode, I8086 &cpu) {
    I8086_INC_WORD(OpCode, cpu);
}

void I8086_INC_SP(BYTE OpCode, I8086 &cpu) {
    I8086_INC_WORD(OpCode, cpu);
}

void I8086_INC_BP(BYTE OpCode, I8086 &cpu) {
    I8086_INC_WORD(OpCode, cpu);
}

void I8086_INC_SI(BYTE OpCode, I8086 &cpu) {
    I8086_INC_WORD(OpCode, cpu);
}

void I8086_INC_DI(BYTE OpCode, I8086 &cpu) {
    I8086_INC_WORD(OpCode, cpu);
}

void I8086_DEC_WORD(const BYTE OpCode, I8086 &cpu) {
    INC_DEC::INC_DEC(cpu, OpCode - DEC_AX, &PerformDEC);
}

void I8086_DEC_AX(BYTE OpCode, I8086 &cpu) {
    I8086_DEC_WORD(OpCode, cpu);
}

void I8086_DEC_CX(BYTE OpCode, I8086 &cpu) {
    I8086_DEC_WORD(OpCode, cpu);
}

void I8086_DEC_DX(BYTE OpCode, I8086 &cpu) {
    I8086_DEC_WORD(OpCode, cpu);
}

void I8086_DEC_BX(BYTE OpCode, I8086 &cpu) {
    I8086_DEC_WORD(OpCode, cpu);
}

void I8086_DEC_SP(BYTE OpCode, I8086 &cpu) {
    I8086_DEC_WORD(OpCode, cpu);
}

void I8086_DEC_BP(BYTE OpCode, I8086 &cpu) {
    I8086_DEC_WORD(OpCode, cpu);
}

void I8086_DEC_SI(BYTE OpCode, I8086 &cpu) {
    I8086_DEC_WORD(OpCode, cpu);
}

void I8086_DEC_DI(BYTE OpCode, I8086 &cpu) {
    I8086_DEC_WORD(OpCode, cpu);
}
