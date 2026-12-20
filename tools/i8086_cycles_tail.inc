// Effective-address calculation (Intel User's Manual Table 2-20).
inline constexpr U16 EA_Direct = 6;
inline constexpr U16 EA_BaseOrIndex = 5;
inline constexpr U16 EA_BaseOrIndexDisp = 9;
inline constexpr U16 EA_BasedIndexedBPDIBXSI = 7;
inline constexpr U16 EA_BasedIndexedBPSIBXDI = 8;
inline constexpr U16 EA_DisplacementExtra = 4;

// Prefixes (Intel Table 2-21).
inline constexpr U16 PrefixCycles = 2;

// Conditional jumps short (Table 97): 16 taken, 4 not taken.
inline constexpr U16 JccNotTaken = 4;
inline constexpr U16 JccTakenExtra = 12;

// JCXZ / LOOP / LOOPZ / LOOPNZ short (Table 97 / Intel Table 2-21).
inline constexpr U16 JcxzNotTaken = 6;
inline constexpr U16 JcxzTakenExtra = 12;
inline constexpr U16 LoopNotTaken = 5;
inline constexpr U16 LoopTakenExtra = 12;
inline constexpr U16 LoopzNotTaken = 6;
inline constexpr U16 LoopzTakenExtra = 12;
inline constexpr U16 LoopnzNotTaken = 5;
inline constexpr U16 LoopnzTakenExtra = 14;

// Shift/rotate by CL (Table 97): 8+4*cl reg, 20+EA+4*cl mem.
inline constexpr U16 ShiftByClPerBit = 4;

// REP string: 9 + per_iteration * executed_iterations. Each Step() executes
// one iteration; the one-time constant (plus prefixes) is charged on the
// completing slice, so the total matches the documented formula.
// MOVS/CMPS/SCAS from Table 97 8086 column; STOS from Table 97 8086 column;
// LODS from Intel Table 2-21 (Table 97 has no REP LODS row).
inline constexpr U16 RepeatConstant[256] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 9, 9, 9, 9, 0, 0, 9, 9, 9, 9, 9, 9,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

inline constexpr U16 RepeatPerIteration[256] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 17, 17, 17, 17, 0, 0, 10, 10, 13, 13, 15, 15,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

// Group opcodes selected by the ModRM.reg extension.
// F6/F7: TEST, (invalid), NOT, NEG, MUL, IMUL, DIV, IDIV.
// Ranges use documented maxima (see CSV notes).
inline constexpr U16 Group3Reg[2][8] = {
    { 4,  0,  3,  3,  77,  98,  90, 112},  // F6 byte
    { 4,  0,  3,  3, 133, 154, 162, 184},  // F7 word
};
inline constexpr U16 Group3Mem[2][8] = {
    { 9,  0, 16, 16,  96, 118,  96, 118},  // F6 byte + EA
    { 9,  0, 16, 16, 168, 160, 168, 190},  // F7 word + EA
};

// FE: INC/DEC byte.
inline constexpr U16 Group4Reg[8] = { 2, 3, 0, 0, 0, 0, 0, 0 };
inline constexpr U16 Group4Mem[8] = {15,15, 0, 0, 0, 0, 0, 0 };

// FF: INC, DEC, CALL near, CALL far mem, JMP near, JMP far mem, PUSH, (invalid).
inline constexpr U16 Group5Reg[8] = { 3, 3, 16, 0, 11, 0, 11, 0 };
inline constexpr U16 Group5Mem[8] = {15,15, 21,37, 18,24, 16, 0 };

}  // namespace I8086Cycles
