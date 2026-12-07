#pragma once
#include "I8080.h"

FORCE_INLINE void PerformDAD(I8080 &cpu, const WORD targetRegister) {
    WORD operand = ReSimFunctionLibrary::DataManipulation::putTwoBytesToLIWord(cpu.H, cpu.L); // we treat paired HL registers as a 16-bit WORD
    U32 result = operand + targetRegister;
    cpu.cycles += 4; // assuming it takes 4 cycles to do 16-bit add

    cpu.L = result & 0xFF;
    ++cpu.cycles;
    cpu.H = (result >> 8) & 0xFF;
    ++cpu.cycles;

    cpu.Status.C((result & 0XFFFF0000) > 0);
}
