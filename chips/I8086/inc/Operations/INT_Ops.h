#pragma once

#include "I8086.h"

// -----------------------------------------------------------------------------
// Interrupt trap stubs -- NOT a full 8086 interrupt controller
// -----------------------------------------------------------------------------
// The simulator has no INTR/NMI lines, no interrupt vector table and no flag
// frame pushing. Instead, the four interrupt-family opcodes record the vector
// and call the public Compute::Stop() setter so that Run() terminates
// deterministically. This keeps malformed/buggy guest code from running away
// while leaving room for a real interrupt controller to replace these stubs.
//
// Trap records live on the CPU instance (I8086::lastTrapVector /
// I8086::trapOccurred) so separate CPUs and parallel tests cannot interfere.
//
// lastTrapVector: 0xFFFF == no trap recorded yet
//                 0xFFFE == IRET (a return, so there is no vector)

// Shared by the INT-family handlers and by the divide-error traps in GRP_Ops.h.
FORCE_INLINE void I8086_Trap(I8086 &cpu, const WORD vector) {
    cpu.lastTrapVector = vector;
    cpu.trapOccurred = true;
    cpu.Stop();  // public setter for Compute::stop_requested (protected)
}

// INT 3 -- debugger breakpoint, fixed vector 3.
inline void I8086_INT_3(BYTE, I8086 &cpu) {
    I8086_Trap(cpu, 3);
}

// INT ib -- software interrupt, vector comes from the immediate byte.
inline void I8086_INT_Ib(BYTE, I8086 &cpu) {
    I8086_Trap(cpu, cpu.Fetch<BYTE>());
}

// INTO -- vector 4 only when OF is set, otherwise a one-byte no-op.
inline void I8086_INTO(BYTE, I8086 &cpu) {
    if (cpu.Status.O)
        I8086_Trap(cpu, 4);
}

// IRET -- consume the three words a real IRET pops (IP, CS, FLAGS) and stop.
// This is still a trap stub: no interrupt frame is restored, only the vector
// sentinel is recorded so callers can see that an IRET was encountered.
inline void I8086_IRET(BYTE, I8086 &cpu) {
    cpu.PC = cpu.PopDataFromStack();
    cpu.CS = cpu.PopDataFromStack();
    cpu.Status.Value = cpu.PopDataFromStack();
    I8086_Trap(cpu, 0xFFFEu);
}
