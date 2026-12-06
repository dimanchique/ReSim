#pragma once

#include "I8086.h"

// HLT ends CPU execution. DecodeInstruction() normally rejects the stop
// opcode before dispatching, but request the stop here as well so HLT behaves
// consistently even if it is ever routed through the regular dispatch table.
static void I8086_HLT(BYTE, I8086 &cpu) {
    cpu.Stop();
}

#warning TODO: need to implement TEST pin handling
static void I8086_WAIT(BYTE, I8086 &cpu) {}

// Segment register overriding is handled in cpu.Step()
static void I8086_ES(BYTE, I8086 &cpu) {}
static void I8086_CS(BYTE, I8086 &cpu) {}
static void I8086_SS(BYTE, I8086 &cpu) {}
static void I8086_DS(BYTE, I8086 &cpu) {}

// LOCK and REP prefixes are consumed in cpu.Step(); the generated dispatch
// table still needs real symbols for these opcodes. They are harmless no-ops
// here (no bus-locking model, no repetition outside Step()).
static void I8086_LOCK(BYTE, I8086 &cpu) {}
static void I8086_REPZ(BYTE, I8086 &cpu) {}
static void I8086_REPNZ(BYTE, I8086 &cpu) {}
