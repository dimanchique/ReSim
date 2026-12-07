#pragma once

#include "I8086_OpCodes_Main.h"
#include "I8086_Status.h"

// Single definition of the short-branch conditions, shared by the JMP handlers
// and by cycle accounting. Keeping this in one place prevents the taken/not-
// taken decision used for timing from drifting away from the actual branch.
inline bool I8086_ConditionHolds(const I8086_OpCodes_Main opCode, const I8086_Status &f) {
    const bool signMismatch = (f.S() != 0) != (f.O() != 0);
    switch (opCode) {
        case JO_Jb:  return f.O() != 0;
        case JNO_Jb: return f.O() == 0;
        case JB_Jb:  return f.C() != 0;
        case JNB_Jb: return f.C() == 0;
        case JZ_Jb:  return f.Z() != 0;
        case JNZ_Jb: return f.Z() == 0;
        case JBE_Jb: return f.Z() != 0 || f.C() != 0;
        case JA_Jb:  return f.Z() == 0 && f.C() == 0;
        case JS_Jb:  return f.S() != 0;
        case JNS_Jb: return f.S() == 0;
        case JPE_Jb: return f.P() != 0;
        case JPO_Jb: return f.P() == 0;
        case JL_Jb:  return signMismatch;
        case JGE_Jb: return !signMismatch;
        case JLE_Jb: return signMismatch || f.Z() != 0;
        case JG_Jb:  return !signMismatch && f.Z() == 0;
        default:     return false;
    }
}
