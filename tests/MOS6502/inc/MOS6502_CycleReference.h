#pragma once

#include "core/types.h"

// Independent test-side cycle reference for MOS6502 addressing modes.
// Deliberately does not call the production IsPageCrossed() helper: otherwise
// a regression in that helper would silently update the expected values too.
namespace MOS6502TestReference {

constexpr bool PageCrossed(const WORD a, const WORD b) noexcept {
    return ((a ^ b) & 0xFF00) != 0;
}

// LDA/LDX/LDY/AND/ORA/EOR/ADC/SBC/CMP with absolute,X or absolute,Y.
constexpr U32 AbsIndexedCycles(const WORD base, const BYTE offset) noexcept {
    const WORD effective = static_cast<WORD>(base + offset);
    return PageCrossed(effective, base) ? 5u : 4u;
}

}  // namespace MOS6502TestReference
