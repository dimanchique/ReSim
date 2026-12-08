#pragma once

#include "core/types.h"
#include "MOS6502_CycleReferenceTable.h"

// Independent test-side cycle reference for MOS6502 addressing modes.
// Deliberately does not call the production IsPageCrossed() helper: otherwise
// a regression in that helper would silently update the expected values too.
namespace MOS6502TestReference {

constexpr bool PageCrossed(const WORD a, const WORD b) noexcept {
    return ((a ^ b) & 0xFF00) != 0;
}

// Absolute,X / Absolute,Y read instructions: base cycles plus the documented
// page-cross penalty, both taken from the independent generated table.
constexpr U32 AbsIndexedCycles(const BYTE opcode, const WORD base,
                               const BYTE offset) noexcept {
    const WORD effective = static_cast<WORD>(base + offset);
    const U32 penalty = PageCrossed(effective, base)
                            ? MOS6502CycleReferenceTable::PageCrossCycles[opcode]
                            : 0u;
    return MOS6502CycleReferenceTable::BaseCycles[opcode] + penalty;
}

}  // namespace MOS6502TestReference
