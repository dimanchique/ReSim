#pragma once

#include "I8086.h"

void I8086_LAHF(BYTE, I8086 &cpu) {
    cpu.AH = static_cast<BYTE>(cpu.Status.Normalized() & 0x00FF);
}

void I8086_SAHF(BYTE, I8086 &cpu) {
    // SAHF only loads SF/ZF/AF/PF/CF from AH. Bits 3 and 5 are not flags on
    // the 8086 (they read 0); bit 1 is hardwired to 1. The upper byte is
    // unaffected, and Normalize() fixes the reserved bits of the merged value.
    const WORD merged = static_cast<WORD>((cpu.Status.Value & 0xFF00) |
                                          (cpu.AH & 0xD5));
    cpu.Status.Value = I8086_Status::Normalize(merged);
}
