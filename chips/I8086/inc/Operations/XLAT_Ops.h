#pragma once

#include "I8086.h"

void I8086_XLAT(BYTE, I8086 &cpu) {
    const WORD offsetValue = static_cast<WORD>(cpu.AL + cpu.BX);
    cpu.AL = cpu.ReadByteSegmented(offsetValue, cpu.GetSegmentValue(cpu.currentSegment));
}
