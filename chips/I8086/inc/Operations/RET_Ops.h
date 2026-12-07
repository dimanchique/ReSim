#pragma once

#include "I8086.h"

// Near RET: pop the return offset into IP. RET Iw additionally adds the
// immediate to SP *after* popping, exactly like the 8086 RET imm16 form.
inline void I8086_RET(BYTE, I8086 &cpu) {
    cpu.PC = cpu.PopDataFromStack();
}

// The immediate belongs to the instruction stream, so it must be fetched
// before IP is replaced by the return address.
inline void I8086_RET_Iw(BYTE, I8086 &cpu) {
    const WORD extra = cpu.Fetch<WORD>();
    cpu.PC = cpu.PopDataFromStack();
    cpu.SP += extra;
}

// Far RET: a far CALL pushes CS first and IP last, so RETF pops IP, then CS.
// RETF Iw again adds the immediate to SP after both words are popped.
inline void I8086_RETF(BYTE, I8086 &cpu) {
    cpu.PC = cpu.PopDataFromStack();
    cpu.CS = cpu.PopDataFromStack();
}

inline void I8086_RETF_Iw(BYTE, I8086 &cpu) {
    const WORD extra = cpu.Fetch<WORD>();
    cpu.PC = cpu.PopDataFromStack();
    cpu.CS = cpu.PopDataFromStack();
    cpu.SP += extra;
}
