#include <gtest/gtest.h>
#include <initializer_list>

#include "I8086.h"
#include "I8086_TestHelpers.h"
#include "bus.h"
#include "memory.h"

// Cycle-accurate (documented 8086) end-to-end tests. Like Integration_Tests.cpp
// these execute raw machine-code bytes with a HLT at the end, so the numbers
// below are the value returned by Run() for a complete program.
//
// All values come from the 8086 column of Table 97 in The Art of Assembly,
// Appendix D, with EA/prefix/repeat details from Intel's 8086 Family User's
// Manual Tables 2-20/2-21. See tools/i8086_cycles_8086.csv.
//
// Note on REP: the documented "9 + N*CX" formula describes the instruction
// body; the F2/F3 prefix itself adds 2 clocks, so every REP expectation below
// includes that extra 2.
class I8086_CyclesFixture : public testing::Test {
protected:
    Memory<DWORD> mem{1024 * 1024};
    I8086 cpu{};
    Bus<DWORD> bus{};

    static constexpr WORD CODE_OFFSET = 0x1000;

    DWORD phys(WORD offset) const { return EFFECTIVE_ADDRESS(offset, cpu.CS); }

    void prepare() {
        cpu.CS = 0x1000;
        cpu.DS = 0x0000;
        cpu.SS = 0x0000;
        cpu.ES = 0x0000;
        cpu.PC = CODE_OFFSET;
        cpu.SP = 0x0300;                 // scratch stack inside the 1 MiB image
        mem.Write(0xFFFC, CODE_OFFSET & 0xFF);
        mem.Write(0xFFFD, CODE_OFFSET >> 8);
    }

    void SetUp() override {
        mem.Reset();
        cpu.Reset();
        cpu.SetStopPredicate(&I8086_StopAtHlt);
        bus.Attach(&mem, 0x0000, 0x000FFFFF);
        cpu.SetBusInstance(&bus);
        prepare();
    }

    void load(std::initializer_list<BYTE> bytes, WORD offset = CODE_OFFSET) {
        DWORD address = phys(offset);
        for (BYTE b : bytes) mem.Write(address++, b);
    }
};

TEST_F(I8086_CyclesFixture, NOP_IsThree) {
    load({0x90, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 3u);
}

TEST_F(I8086_CyclesFixture, MOV_RegReg_IsTwo) {
    load({0x89, 0xC3, 0xF4});   // MOV BX, AX
    EXPECT_EQ(cpu.RunUnpaced(), 2u);
}

TEST_F(I8086_CyclesFixture, MOV_RegMem_IsEightPlusEA) {
    cpu.BX = 0x0100;            // [BX] => EA 5
    mem.Write(0x0100, 0x34);
    mem.Write(0x0101, 0x12);
    load({0x8B, 0x07, 0xF4});   // MOV AX, [BX]
    EXPECT_EQ(cpu.RunUnpaced(), 8u + 5u);
}

TEST_F(I8086_CyclesFixture, MOV_RegDirectMem_IsEightPlusSix) {
    mem.Write(0x0100, 0x34);
    mem.Write(0x0101, 0x12);
    load({0x8B, 0x1E, 0x00, 0x01, 0xF4});   // MOV BX, [0x0100]
    EXPECT_EQ(cpu.RunUnpaced(), 8u + 6u);
}

TEST_F(I8086_CyclesFixture, MOV_RegMemDisp_IsEightPlusNine) {
    cpu.BX = 0x0100;            // [BX+disp] => EA 9
    load({0x8B, 0x47, 0x02, 0xF4});   // MOV AX, [BX+2]
    EXPECT_EQ(cpu.RunUnpaced(), 8u + 9u);
}

TEST_F(I8086_CyclesFixture, MOV_RegBPPlusDI_IsEightPlusSeven) {
    cpu.SS = 0x0000;
    cpu.BP = 0x0100;
    cpu.DI = 0x0020;
    load({0x8B, 0x03, 0xF4});   // MOV AX, [BP+DI] => EA 7
    EXPECT_EQ(cpu.RunUnpaced(), 8u + 7u);
}

TEST_F(I8086_CyclesFixture, MOV_RegBPPlusSIDisp_IsEightPlusTwelve) {
    cpu.SS = 0x0000;
    cpu.BP = 0x0100;
    cpu.SI = 0x0020;
    load({0x8B, 0x42, 0x02, 0xF4});   // MOV AX, [BP+SI+2] => EA 12
    EXPECT_EQ(cpu.RunUnpaced(), 8u + 12u);
}

TEST_F(I8086_CyclesFixture, ADD_RegReg_IsThree) {
    load({0x01, 0xC3, 0xF4});   // ADD BX, AX
    EXPECT_EQ(cpu.RunUnpaced(), 3u);
}

TEST_F(I8086_CyclesFixture, ADD_RegMem_IsNinePlusEA) {
    cpu.BX = 0x0100;
    load({0x03, 0x07, 0xF4});   // ADD AX, [BX]
    EXPECT_EQ(cpu.RunUnpaced(), 9u + 5u);
}

TEST_F(I8086_CyclesFixture, ADD_MemReg_IsSixteenPlusEA) {
    cpu.BX = 0x0100;
    load({0x01, 0x07, 0xF4});   // ADD [BX], AX
    EXPECT_EQ(cpu.RunUnpaced(), 16u + 5u);
}

TEST_F(I8086_CyclesFixture, ADC_AccumulatorImm8_IsFour) {
    load({0x14, 0x01, 0xF4});   // ADC AL, 1
    EXPECT_EQ(cpu.RunUnpaced(), 4u);
}

TEST_F(I8086_CyclesFixture, ADD_AccumulatorImm16_IsFour) {
    load({0x05, 0x01, 0x00, 0xF4});   // ADD AX, 1
    EXPECT_EQ(cpu.RunUnpaced(), 4u);
}

TEST_F(I8086_CyclesFixture, INC_Reg16_IsThree) {
    load({0x40, 0xF4});         // INC AX
    EXPECT_EQ(cpu.RunUnpaced(), 3u);
}

TEST_F(I8086_CyclesFixture, DEC_Reg16_IsThree) {
    load({0x48, 0xF4});         // DEC AX
    EXPECT_EQ(cpu.RunUnpaced(), 3u);
}

TEST_F(I8086_CyclesFixture, INC_ByteReg_IsTwo) {
    load({0xFE, 0xC0, 0xF4});   // INC AL (PDF: inc reg8 = 2)
    EXPECT_EQ(cpu.RunUnpaced(), 2u);
}

TEST_F(I8086_CyclesFixture, DEC_ByteReg_IsThree) {
    load({0xFE, 0xC8, 0xF4});   // DEC AL (PDF: dec reg8 = 3)
    EXPECT_EQ(cpu.RunUnpaced(), 3u);
}

TEST_F(I8086_CyclesFixture, JMP_Short_IsFifteen) {
    load({0xEB, 0x00, 0xF4});   // JMP +0
    EXPECT_EQ(cpu.RunUnpaced(), 15u);
}

TEST_F(I8086_CyclesFixture, JMP_Near_IsFifteen) {
    load({0xE9, 0x00, 0x00, 0xF4});   // JMP near +0
    EXPECT_EQ(cpu.RunUnpaced(), 15u);
}

TEST_F(I8086_CyclesFixture, Jcc_Taken_IsSixteen) {
    cpu.Status.Z(1);
    load({0x74, 0x00, 0xF4});   // JZ +0
    EXPECT_EQ(cpu.RunUnpaced(), 16u);
}

TEST_F(I8086_CyclesFixture, Jcc_NotTaken_IsFour) {
    cpu.Status.Z(0);
    load({0x74, 0x00, 0xF4});   // JZ +0
    EXPECT_EQ(cpu.RunUnpaced(), 4u);
}

TEST_F(I8086_CyclesFixture, CALL_Near_IsNineteen) {
    load({0xE8, 0x00, 0x00, 0xF4});   // CALL next instruction
    EXPECT_EQ(cpu.RunUnpaced(), 19u);
}

TEST_F(I8086_CyclesFixture, RET_Near_IsSixteen) {
    const WORD returnOffset = CODE_OFFSET + 1;   // HLT sits right after RET
    mem.Write(0x0300, returnOffset & 0xFF);
    mem.Write(0x0301, returnOffset >> 8);
    load({0xC3, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 16u);
}

TEST_F(I8086_CyclesFixture, PUSH_Reg_IsEleven) {
    load({0x50, 0xF4});         // PUSH AX
    EXPECT_EQ(cpu.RunUnpaced(), 11u);
}

TEST_F(I8086_CyclesFixture, POP_Reg_IsEight) {
    mem.Write(0x0300, 0x34);
    mem.Write(0x0301, 0x12);
    load({0x58, 0xF4});         // POP AX
    EXPECT_EQ(cpu.RunUnpaced(), 8u);
}

TEST_F(I8086_CyclesFixture, MOVSB_IsEighteen) {
    cpu.SI = 0x0200;
    cpu.DI = 0x0210;
    load({0xA4, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 18u);
}

TEST_F(I8086_CyclesFixture, STOSB_IsEleven) {
    cpu.DI = 0x0210;
    load({0xAA, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 11u);
}

TEST_F(I8086_CyclesFixture, LODSB_IsTwelve) {
    cpu.SI = 0x0200;
    load({0xAC, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 12u);
}

TEST_F(I8086_CyclesFixture, CMPSB_IsTwentyTwo) {
    cpu.SI = 0x0200;
    cpu.DI = 0x0210;
    load({0xA6, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 22u);
}

TEST_F(I8086_CyclesFixture, SCASB_IsFifteen) {
    cpu.DI = 0x0210;
    load({0xAE, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 15u);
}

TEST_F(I8086_CyclesFixture, REP_MOVSB_CX3_IsFormulaPlusPrefix) {
    cpu.CX = 3;
    cpu.SI = 0x0200;
    cpu.DI = 0x0210;
    load({0xF2, 0xA4, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 2u + 9u + 17u * 3u);
}

TEST_F(I8086_CyclesFixture, REP_MOVSB_WithZeroCX_StillPaysFormulaConstant) {
    cpu.CX = 0;
    cpu.SI = 0x0200;
    cpu.DI = 0x0210;
    load({0xF2, 0xA4, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 2u + 9u);
}

TEST_F(I8086_CyclesFixture, REP_STOSB_CX2_UsesDocumentedFormula) {
    cpu.CX = 2;
    cpu.DI = 0x0210;
    load({0xF3, 0xAA, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 2u + 9u + 10u * 2u);
}

TEST_F(I8086_CyclesFixture, REP_LODSB_CX2_UsesIntelFormula) {
    cpu.CX = 2;
    cpu.SI = 0x0200;
    load({0xF2, 0xAC, 0xF4});   // Table 97 has no REP LODS row: Intel 9+13/rep
    EXPECT_EQ(cpu.RunUnpaced(), 2u + 9u + 13u * 2u);
}

TEST_F(I8086_CyclesFixture, REPZ_CMPSB_ChargesOnlyExecutedIterations) {
    cpu.CX = 3;
    cpu.SI = 0x0200;
    cpu.DI = 0x0210;
    mem.Write(0x0200, 0x11);
    mem.Write(0x0210, 0x22);    // first compare makes ZF=0 -> early exit
    load({0xF3, 0xA6, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 2u + 9u + 17u * 1u);
}

TEST_F(I8086_CyclesFixture, SHL_ByOne_IsTwo) {
    load({0xD0, 0xE0, 0xF4});   // SHL AL, 1
    EXPECT_EQ(cpu.RunUnpaced(), 2u);
}

TEST_F(I8086_CyclesFixture, SHL_ByCL_IsEightPlusFourPerBit) {
    cpu.CL = 2;
    load({0xD2, 0xE0, 0xF4});   // SHL AL, CL
    EXPECT_EQ(cpu.RunUnpaced(), 8u + 4u * 2u);
}

TEST_F(I8086_CyclesFixture, SHL_MemByCL_IncludesEA) {
    cpu.CL = 1;
    cpu.BX = 0x0100;
    load({0xD2, 0x27, 0xF4});   // SHL BYTE PTR [BX], CL => 20+EA+4*CL
    EXPECT_EQ(cpu.RunUnpaced(), 20u + 5u + 4u * 1u);
}

TEST_F(I8086_CyclesFixture, MUL_Reg8_UsesDocumentedMaximum) {
    cpu.AL = 3;
    load({0xF6, 0xE0, 0xF4});   // MUL AL (70-77 on the 8086 -> 77)
    EXPECT_EQ(cpu.RunUnpaced(), 77u);
}

TEST_F(I8086_CyclesFixture, DAA_IsFour) {
    load({0x27, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 4u);
}

TEST_F(I8086_CyclesFixture, IN_AL_Immediate_IsTen) {
    load({0xE4, 0x00, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 10u);
}

TEST_F(I8086_CyclesFixture, XLAT_IsEleven) {
    load({0xD7, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 11u);
}

TEST_F(I8086_CyclesFixture, SegmentOverridePrefix_IsTwoPlusInstruction) {
    load({0x3E, 0x90, 0xF4});   // DS override + NOP
    EXPECT_EQ(cpu.RunUnpaced(), 2u + 3u);
}

TEST_F(I8086_CyclesFixture, LOCKPrefix_IsTwoPlusInstruction) {
    load({0xF0, 0x90, 0xF4});   // LOCK + NOP
    EXPECT_EQ(cpu.RunUnpaced(), 2u + 3u);
}

TEST_F(I8086_CyclesFixture, LOOP_NotTaken_IsFive) {
    cpu.CX = 1;                 // decremented to 0 -> no branch
    load({0xE2, 0x00, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 5u);
}

TEST_F(I8086_CyclesFixture, LOOP_Taken_IsSeventeen) {
    cpu.CX = 2;                 // decremented to 1 -> branch
    load({0xE2, 0x00, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 17u);
}

TEST_F(I8086_CyclesFixture, JCXZ_Taken_IsEighteen) {
    cpu.CX = 0;
    load({0xE3, 0x00, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 18u);
}

TEST_F(I8086_CyclesFixture, JCXZ_NotTaken_IsSix) {
    cpu.CX = 1;
    load({0xE3, 0x00, 0xF4});
    EXPECT_EQ(cpu.RunUnpaced(), 6u);
}

TEST_F(I8086_CyclesFixture, CALL_Reg16_IsSixteen) {
    cpu.AX = CODE_OFFSET + 2;   // target the HLT after FF D0
    load({0xFF, 0xD0, 0xF4});   // CALL AX
    EXPECT_EQ(cpu.RunUnpaced(), 16u);
}

TEST_F(I8086_CyclesFixture, INC_MemByte_IsFifteenPlusEA) {
    cpu.BX = 0x0100;
    load({0xFE, 0x07, 0xF4});   // INC BYTE PTR [BX]
    EXPECT_EQ(cpu.RunUnpaced(), 15u + 5u);
}

TEST_F(I8086_CyclesFixture, ESC_RegForm_IsTwo) {
    load({0xD8, 0xC0, 0xF4});   // ESC with ModRM mod=11
    EXPECT_EQ(cpu.RunUnpaced(), 2u);
}
