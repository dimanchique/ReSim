#pragma once

// Test-side, documentation-only 8086 cycle reference.
//
// This header deliberately does NOT read chips/I8086/inc/I8086_Cycles.h:
// reusing the implementation's own tables would make the assertion
// tautological. Instead it uses I8086_CycleReferenceTable.h, an independent
// copy generated from tools/i8086_cycles_8086.csv (8086 column of Table 97,
// cross-checked with Intel's 8086 Family User's Manual Tables 2-20/2-21),
// plus an independent copy of the group-extension and EA tables.

#include "I8086.h"
#include "I8086_CycleReferenceTable.h"

namespace I8086CycleReference {

// Effective-address clocks from Intel Table 2-20 (no segment override).
inline U32 EffectiveAddressCycles(const BYTE mod, const BYTE rm) {
    if (mod == 0)
        return rm == 6 ? 6 : 5;  // direct displacement / base or index only
    // mod == 01 or 10: base+index gets an additional 4 clocks of displacement.
    if (rm == 0 || rm == 3)
        return 11;               // BX+SI / BP+DI: 7 + 4
    if (rm == 1 || rm == 2)
        return 12;               // BX+DI / BP+SI: 8 + 4
    return 9;                    // SI / DI / BP / BX: 5 + 4
}

inline bool IsPrefix(const BYTE opCode) {
    // Each prefix costs 2 clocks (Intel Table 2-21). The functional fixtures
    // do not generate prefixes, but counting them here keeps the helper honest.
    return opCode == 0xF0 || opCode == 0xF2 || opCode == 0xF3 ||
           opCode == 0x26 || opCode == 0x2E || opCode == 0x36 || opCode == 0x3E;
}

inline BYTE ReadCodeByte(const I8086 &cpu, const DWORD address) {
    // I8086::ReadByte() is a pure bus read but is not declared const.
    return const_cast<I8086 &>(cpu).ReadByte(address);
}

// Documented cycle count for the single instruction that starts at
// instructionAddress. The caller must invoke it on the *encoded* instruction:
// fixtures capture the address before writing bytes and before cpu.RunUnpaced().
inline U32 ExpectedCycles(const I8086 &cpu, DWORD instructionAddress) {
    U32 total = 0;
    BYTE opCode = ReadCodeByte(cpu, instructionAddress);
    while (IsPrefix(opCode)) {
        total += 2;
        opCode = ReadCodeByte(cpu, ++instructionAddress);
    }

    const U32 base = I8086CycleReferenceTable::Base[opCode];
    if (!I8086CycleReferenceTable::HasModRM[opCode])
        return total + base;

    const BYTE modReg = ReadCodeByte(cpu, instructionAddress + 1);
    const BYTE mod = static_cast<BYTE>(modReg >> 6);
    const BYTE reg = static_cast<BYTE>((modReg >> 3) & 7);
    const BYTE rm = static_cast<BYTE>(modReg & 7);
    const bool registerForm = mod == 3;

    U32 instructionBase = registerForm ? base
                                       : I8086CycleReferenceTable::BaseMem[opCode];
    U32 extra = registerForm ? 0 : EffectiveAddressCycles(mod, rm);

    // The CSV has one row per opcode, so per-/reg timings come from an
    // independent copy of the documented group tables.
    switch (opCode) {
        case 0x80: case 0x81: case 0x83:
            // All eight GRP1 extensions are 4 reg / 17+EA mem (CSV base row).
            break;
        case 0xF6: case 0xF7: {
            // F6/F7: TEST, (reserved), NOT, NEG, MUL, IMUL, DIV, IDIV.
            // Variable-timing MUL/DIV/IMUL/IDIV use documented maxima.
            static constexpr U32 kReg[2][8] = {
                {  4, 0,  3,  3,  77,  98,  90, 112},  // F6 byte
                {  4, 0,  3,  3, 133, 154, 162, 184},  // F7 word
            };
            static constexpr U32 kMem[2][8] = {
                {  9, 0, 16, 16,  96, 118,  96, 118},  // F6 byte + EA
                {  9, 0, 16, 16, 168, 160, 168, 190},  // F7 word + EA
            };
            const bool word = opCode == 0xF7;
            instructionBase = registerForm ? kReg[word][reg] : kMem[word][reg];
            break;
        }
        case 0xFE: {
            // FE /0 INC, /1 DEC (byte).
            static constexpr U32 kReg[8] = {2, 3, 0, 0, 0, 0, 0, 0};
            static constexpr U32 kMem[8] = {15, 15, 0, 0, 0, 0, 0, 0};
            instructionBase = registerForm ? kReg[reg] : kMem[reg];
            break;
        }
        case 0xFF: {
            // FF INC, DEC, CALL near, CALL far, JMP near, JMP far, PUSH, (res).
            static constexpr U32 kReg[8] = {3, 3, 16, 0, 11, 0, 11, 0};
            static constexpr U32 kMem[8] = {15, 15, 21, 37, 18, 24, 16, 0};
            instructionBase = registerForm ? kReg[reg] : kMem[reg];
            break;
        }
        case 0xD2: case 0xD3:
            // Shift/rotate by CL: 8+4*cl reg, 20+EA+4*cl mem.
            extra += 4u * cpu.CL;
            break;
        default:
            // D0/D1 (count=1) and every ordinary mod-reg-r/m opcode use the
            // documented base rows from the CSV.
            break;
    }

    return total + instructionBase + extra;
}

}  // namespace I8086CycleReference
