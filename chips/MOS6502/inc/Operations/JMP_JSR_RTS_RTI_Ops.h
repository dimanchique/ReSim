#pragma once
#include "MOS6502.h"

/**
 * @brief Jump
 * @addressing Absolute
 * @details Sets the program counter to the address specified by the operand.
 * @param cpu MOS6502 struct instance.
 */
void MOS6502_JMP_ABS(MOS6502 &cpu) {
    cpu.PC = cpu.FetchWord();
}

/**
 * @brief Jump
 * @addressing Indirect
 * @details Sets the program counter to the address specified by the operand.
 * @note Replicates the NMOS 6502 page-wrap bug: the high byte is fetched from
 * the same page as the pointer's low byte.
 * @param cpu MOS6502 struct instance.
 */
void MOS6502_JMP_IND(MOS6502 &cpu) {
    // The NMOS 6502 has a hardware bug: the high byte is fetched from the
    // same 256-byte page as the low byte (JMP ($12FF) reads $12FF/$1200).
    const WORD targetAddress = cpu.FetchWord();
    const BYTE low = cpu.ReadByte(targetAddress);
    const WORD highAddress = static_cast<WORD>(
        (targetAddress & 0xFF00) | ((targetAddress + 1) & 0x00FF));
    const BYTE high = cpu.ReadByte(highAddress);
    cpu.PC = static_cast<WORD>(low | (high << 8));
}

/**
 * @brief Jump to Subroutine
 * @addressing Absolute
 * @details The JSR instruction pushes the address (minus one) of the return point on to the stack
 * and sets the program counter to the target memory address.
 * @param cpu MOS6502 struct instance.
 */
void MOS6502_JSR_ABS(MOS6502 &cpu) {
    const WORD targetAddress = cpu.FetchWord();
    cpu.PushProgramCounterToStack();
    cpu.PC = targetAddress;
    ++cpu.cycles;
}

/**
 * @brief Return from Subroutine
 * @addressing Implied
 * @details The RTS instruction is used at the end of a subroutine to return to the calling routine.
 * It pulls the program counter (minus one) from the stack.
 * @param cpu MOS6502 struct instance.
 */
void MOS6502_RTS_IMPL(MOS6502 &cpu) {
    cpu.PC = cpu.PopAddressFromStack();
    ++cpu.cycles;
}

/**
 * @brief Force Interrupt
 * @addressing Implied
 * @details The BRK instruction forces the generation of an interrupt request.
 * The program counter and processor status are pushed on the stack
 * then the IRQ interrupt vector at $FFFE/FFFF is loaded into the PC and the break flag in the status set to one.
 * @param cpu MOS6502 struct instance.
 */
void MOS6502_BRK_IMPL(MOS6502 &cpu) {
    cpu.TakeBrk();
}

/**
 * @brief Return from Interrupt
 * @addressing Implied
 * @details The RTI instruction is used at the end of an interrupt processing routine.
 * It pulls the processor flags from the stack followed by the program counter.
 * @param cpu MOS6502 struct instance.
 */
void MOS6502_RTI_IMPL(MOS6502 &cpu) {
    // RTI is 6 cycles: one opcode fetch (already counted by Step()), three
    // stack reads and two internal cycles. PopStatusFromStack() charges 3,
    // the remaining two reads charge 2, so the handler adds 5 in total.
    cpu.PopStatusFromStack();
    cpu.SP++;
    const BYTE low = cpu.ReadByte(cpu.StackPointerToAddress());
    cpu.SP++;
    const BYTE high = cpu.ReadByte(cpu.StackPointerToAddress());
    cpu.PC = static_cast<WORD>(low | (high << 8));
}
