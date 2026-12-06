#pragma once

class MOS6502;

/** Handler signature used by the generated hot opcode table. */
using MOS6502_OpHandler = void (*)(MOS6502 &);
