#pragma once

#include "I8086.h"

// -----------------------------------------------------------------------------
// 8086 interrupt model
// -----------------------------------------------------------------------------
// The interrupt vector table lives at physical 0x00000..0x003FF. Each entry is
// two little-endian words: IP at vector*4, CS at vector*4+2.
//
// A hardware or software interrupt first fetches CS:IP from the vector, then
// pushes the current FLAGS, CS and IP (so the stack holds IP/CS/FLAGS from low
// to high) and clears IF and TF. Fetching first matters when the stack wraps
// onto the vector table. IRET reverses the frame.
//
// Software interrupts and divide errors are recorded in lastTrapVector /
// trapOccurred so a host can observe which vector was serviced. Externally
// requested INTR/NMI vectors use the same routine.
//
// INTR (maskable) and NMI (non-maskable) lines are sampled by I8086::Step()
// between instructions; see RequestInterrupt()/RequestNmi() in I8086.h.

// Shared interrupt sequence used by INT/INTO/INT3, IRET's inverse, divide
// errors and the external INTR/NMI lines.
FORCE_INLINE void I8086_Interrupt(I8086 &cpu, const WORD vector) {
    cpu.lastTrapVector = vector;
    cpu.trapOccurred = true;

    // Fetch the handler address before pushing. A stack that wraps around the
    // top of memory can overlap the vector table (e.g. SS:SP = FFFF:0011), and
    // the 8086 must use the original vector, not one clobbered by its own
    // interrupt frame.
    const DWORD vectorAddress = static_cast<DWORD>(vector) * 4u;
    const WORD handlerIp = cpu.Read<WORD>(vectorAddress);
    const WORD handlerCs = cpu.Read<WORD>(vectorAddress + 2);

    cpu.PushDataToStack(cpu.Status.Normalized());
    cpu.Status.I(0);
    cpu.Status.T(0);

    cpu.PushDataToStack(cpu.CS);
    cpu.PushDataToStack(cpu.PC);

    cpu.PC = handlerIp;
    cpu.CS = handlerCs;
}

// INT 3 -- debugger breakpoint, fixed vector 3.
inline void I8086_INT_3(BYTE, I8086 &cpu) {
    I8086_Interrupt(cpu, 3);
}

// INT ib -- software interrupt, vector comes from the immediate byte.
inline void I8086_INT_Ib(BYTE, I8086 &cpu) {
    I8086_Interrupt(cpu, cpu.Fetch<BYTE>());
}

// INTO -- vector 4 only when OF is set, otherwise a one-byte no-op.
inline void I8086_INTO(BYTE, I8086 &cpu) {
    if (cpu.Status.O())
        I8086_Interrupt(cpu, 4);
}

// IRET -- pop IP, CS and FLAGS from the interrupt frame. The next Step()
// samples INTR again, so a restored IF=1 takes effect immediately.
inline void I8086_IRET(BYTE, I8086 &cpu) {
    cpu.PC = cpu.PopDataFromStack();
    cpu.CS = cpu.PopDataFromStack();
    cpu.Status.Value = I8086_Status::Normalize(cpu.PopDataFromStack());
}
