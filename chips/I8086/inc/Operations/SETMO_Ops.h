#pragma once

#include "I8086.h"

// Undocumented 8086 group-2 /6 instruction (SETMO). It stores all ones into
// the destination (0xFF / 0xFFFF) regardless of the shift count, then clears
// CF/AF/OF and updates SF/ZF/PF from the stored value. The 8086 hardware test
// suite exercises it through D0/D1 /6 and D2/D3 /6.
template<typename T>
inline void SETMO(I8086 &cpu, const ModRegByte &modReg) {
    const OperandSize opSize = std::is_same_v<T, BYTE> ? OperandSize::BYTE : OperandSize::WORD;
    const InstructionData<T> data = cpu.GetInstructionDataNoFetch<T>(
            opSize, InstructionDirection::MemReg_Imm, modReg);

    const T allOnes = static_cast<T>(~static_cast<T>(0));
    data.leftOp.set(cpu, allOnes);

    cpu.Status.C = 0;
    cpu.Status.A = 0;
    cpu.Status.O = 0;
    cpu.Status.UpdateStatusByValue(allOnes, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
}

// D2/D3 /6 form: CL is the encoded count. A count of zero performs no store
// and leaves every flag untouched, like the documented shifts/rotates.
template<typename T>
inline void SETMO_ByCL(I8086 &cpu, const ModRegByte &modReg) {
    if (cpu.CL == 0) {
        // A zero count performs no store, but the ModRM displacement still
        // belongs to this instruction and must be consumed.
        const OperandSize opSize = std::is_same_v<T, BYTE> ? OperandSize::BYTE : OperandSize::WORD;
        (void) cpu.GetInstructionDataNoFetch<T>(opSize, InstructionDirection::MemReg_Imm, modReg);
        return;
    }
    SETMO<T>(cpu, modReg);
}
