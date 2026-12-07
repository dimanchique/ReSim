#pragma once

// Intel pseudocode (both instructions):
//   old_AL = AL; old_AF = AF; old_CF = CF; CF = 0;
//   if ((AL & 0x0F) > 9 || old_AF) { AL += / -= 6; CF = old_CF or carry/borrow; AF = 1; }
//   else AF = 0;
//   if (high_digit_bad || old_CF || (high digit == 9 && low digit invalid && !old_AF))
//       { AL += / -= 0x60; CF = 1; }
// The high-digit test uses the original AL's high nibble, not AL > 0x99:
// 0x9A with AF set has a valid decimal high digit 9 and must not receive the
// 0x60 correction, while 0x9A with AF clear does (an 8086 quirk captured by
// the hardware test suite). Values 0xA0..0xFF always take the correction.

FORCE_INLINE bool I8086_DecimalHighCorrection(const BYTE oldAL, const bool oldAF, const bool oldCF) {
    const BYTE highDigit = oldAL & 0xF0;
    if (highDigit > 0x90 || oldCF)
        return true;
    // 0x9A..0x9F: the low digit is invalid but the high digit is valid 9.
    // The 8086 corrects the high digit only when AF was clear before the
    // instruction; with AF set the hardware skips the 0x60 step.
    return highDigit == 0x90 && (oldAL & 0x0F) > 9 && !oldAF;
}

void I8086_DAA(BYTE, I8086 &cpu) {
    const BYTE oldAL = cpu.AL;
    const bool oldAF = cpu.Status.A;
    const bool oldCF = cpu.Status.C;

    cpu.Status.C = 0;
    if ((oldAL & 0x0F) > 9 || oldAF) {
        const BYTE adjusted = cpu.AL + 6;
        cpu.Status.C = oldCF || (adjusted < cpu.AL);
        cpu.AL = adjusted;
        cpu.Status.A = 1;
    } else {
        cpu.Status.A = 0;
    }

    if (I8086_DecimalHighCorrection(oldAL, oldAF, oldCF)) {
        cpu.AL += 0x60;
        cpu.Status.C = 1;
    }

    cpu.Status.UpdateStatusByValue(cpu.AL, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
}

void I8086_DAS(BYTE, I8086 &cpu) {
    const BYTE oldAL = cpu.AL;
    const bool oldAF = cpu.Status.A;
    const bool oldCF = cpu.Status.C;

    cpu.Status.C = 0;
    if ((oldAL & 0x0F) > 9 || oldAF) {
        const BYTE adjusted = cpu.AL - 6;
        cpu.Status.C = oldCF || (adjusted > cpu.AL);
        cpu.AL = adjusted;
        cpu.Status.A = 1;
    } else {
        cpu.Status.A = 0;
    }

    if (I8086_DecimalHighCorrection(oldAL, oldAF, oldCF)) {
        cpu.AL -= 0x60;
        cpu.Status.C = 1;
    }

    cpu.Status.UpdateStatusByValue(cpu.AL, I8086_Status_S | I8086_Status_Z | I8086_Status_P);
}
