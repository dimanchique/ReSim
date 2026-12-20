#pragma once
#include "I8086_TestingSuite.h"

class I8086_GroupFixture : public I8086_TestFixture {
public:

    template<typename T>
    void TestMemoryInstruction(DWORD memAddress, T memValue, I8086_OpCodes_Main opCode, ModRegByteConstructor &modRegConstructor, BYTE regOverride) {
        // given:
        const DWORD instructionAddress = effectiveAddress;  // before any bytes are written

        mem[memAddress] = memValue & 0xFF;
        if (std::is_same_v<T, WORD>)
            mem[memAddress + 1] = (memValue >> 8) & 0xFF;

        modRegConstructor.size = std::is_same_v<T, WORD> ? OperandSize::WORD : OperandSize::BYTE;
        BYTE modRegByte = modRegConstructor.MakeModByte();
        ModRegByte modRegModified = ModRegByte(modRegByte);
        modRegModified.reg = regOverride;
        modRegByte = modRegModified.value;

        mem[effectiveAddress++] = opCode;
        mem[effectiveAddress++] = modRegByte;

        if (modRegConstructor.leftOp.memData.mode == modeDirect) {
            mem[effectiveAddress++] = memAddress & 0xFF;
            mem[effectiveAddress++] = (memAddress >> 8) & 0xFF;
        }

        if (modRegConstructor.leftOp.memData.dispSize > 0) {
            mem[effectiveAddress++] = modRegConstructor.leftOp.memData.dispValue & 0xFF;
            if (modRegConstructor.leftOp.memData.dispSize > 1)
                mem[effectiveAddress++] = (modRegConstructor.leftOp.memData.dispValue >> 8) & 0xFF;
        }

        mem[effectiveAddress++] = I8086_OpCodes_Main::HLT;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        cyclesExpected = I8086CycleReference::ExpectedCycles(cpu, instructionAddress);
        CheckCyclesCount();
    }

    template<typename T>
    void TestRegisterInstruction(T* regValue, T refValue, I8086_OpCodes_Main opCode, const BYTE* reg, BYTE regOverride) {
        // given:
        const DWORD instructionAddress = effectiveAddress;  // before any bytes are written

        ModRegByteConstructor modReg;

        modReg.leftOp.archetype = OperandArchetype::Reg;
        modReg.rightOp.archetype = OperandArchetype::Reg;

        modReg.size = std::is_same_v<T, WORD> ? OperandSize::WORD : OperandSize::BYTE;
        modReg.rightOp.regData = *reg;

        BYTE modRegByte = modReg.MakeModByte();

        ModRegByte modRegModified = ModRegByte(modRegByte);
        modRegModified.reg = regOverride;
        modRegByte = modRegModified.value;

        mem[effectiveAddress++] = opCode;
        mem[effectiveAddress++] = modRegByte;

        mem[effectiveAddress++] = I8086_OpCodes_Main::HLT;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        cyclesExpected = I8086CycleReference::ExpectedCycles(cpu, instructionAddress);
        CheckCyclesCount();

        // Result of ExGx is always in memory
        EXPECT_EQ((T)(*regValue), (T)(refValue));
    }
};
