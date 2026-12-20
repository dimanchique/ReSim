#pragma once

#include "I8086.h"
#include "I8086_OpCodes_Main.h"

// Test programs are finite and end with HLT. The real CPU treats HLT as a
// wait-for-interrupt instruction, so fixtures install this captureless
// predicate to turn it back into a program stop sentinel. Tests that exercise
// the real HLT wait mode clear the predicate with SetStopPredicate(nullptr).
inline bool I8086_StopAtHlt(const I8086 &, const BYTE opCode) noexcept {
    return opCode == I8086_OpCodes_Main::HLT;
}
