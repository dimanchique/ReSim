#pragma once
#include "I8086_TestingSuite.h"

class I8086_SingleOpFixture : public I8086_TestFixture {
public:
    template<typename T>
    void TestAccumulatorWithImmediateData(T initialValue, T memValue, I8086_OpCodes_Main opCode) {
        // given:
        const DWORD instructionAddress = effectiveAddress;  // before any bytes are written

        if (std::is_same_v<T, BYTE>)
            cpu.AL = initialValue;
        else
            cpu.AX = initialValue;

        mem[effectiveAddress++] = opCode;
        mem[effectiveAddress++] = memValue & 0xFF;
        if (!std::is_same_v<T, BYTE>)
            mem[effectiveAddress++] = (memValue >> 8) & 0xFF;
        mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        cyclesExpected = I8086CycleReference::ExpectedCycles(cpu, instructionAddress);
        CheckCyclesCount();
    }

    void TestImpliedInstruction(I8086_OpCodes_Main opCode, ModRegByteConstructor &modRegConstructor) {
        const DWORD instructionAddress = effectiveAddress;  // before any bytes are written

        mem[effectiveAddress++] = opCode;
        mem[effectiveAddress++] = modRegConstructor.MakeModByte();
        mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        cyclesExpected = I8086CycleReference::ExpectedCycles(cpu, instructionAddress);
        CheckCyclesCount();
    }

    template<typename T>
    void TestImmediateInstruction(I8086_OpCodes_Main opCode, ModRegByteConstructor &modRegConstructor, T memValue) {
        const DWORD instructionAddress = effectiveAddress;  // before any bytes are written

        mem[effectiveAddress++] = opCode;
        mem[effectiveAddress++] = modRegConstructor.MakeModByte();
        mem[effectiveAddress++] = memValue & 0xFF;
        if (!std::is_same_v<T, BYTE>)
            mem[effectiveAddress++] = (memValue >> 8) & 0xFF;
        mem[effectiveAddress] = I8086_OpCodes_Main::HLT;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        cyclesExpected = I8086CycleReference::ExpectedCycles(cpu, instructionAddress);
        CheckCyclesCount();
    }
};
