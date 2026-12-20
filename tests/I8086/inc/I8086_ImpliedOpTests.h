#pragma once
#include "I8086_TestingSuite.h"

class I8086_ImpliedOpFixture : public I8086_TestFixture {
public:
    void TestImpliedInstruction(I8086_OpCodes_Main opCode) {
        // given:
        const DWORD instructionAddress = effectiveAddress;  // before any bytes are written

        mem[effectiveAddress++] = opCode;
        mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        cyclesExpected = I8086CycleReference::ExpectedCycles(cpu, instructionAddress);
        CheckCyclesCount();
    }

    // Two-byte implied instructions (AAM ib / AAD ib) must see their encoded
    // immediate byte. Previously the following HLT was silently consumed as
    // the immediate, so the fixture was reading a phantom ModRM/immediate byte.
    void TestImpliedInstructionWithImmediate(I8086_OpCodes_Main opCode, BYTE immediate) {
        // given:
        const DWORD instructionAddress = effectiveAddress;  // before any bytes are written

        mem[effectiveAddress++] = opCode;
        mem[effectiveAddress++] = immediate;
        mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        // AAM/AAD have no ModRM byte: ExpectedCycles uses their documented
        // register/inherent base from the CSV (AAM 83, AAD 60).
        cyclesExpected = I8086CycleReference::ExpectedCycles(cpu, instructionAddress);
        CheckCyclesCount();
    }
};
