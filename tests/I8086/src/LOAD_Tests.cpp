#include "I8086_TestingSuite.h"

class I8086_LOAD_Fixture : public I8086_TestFixture{};

TEST_F(I8086_LOAD_Fixture, LOAD_Gv_M) {
    // given:
    cpu.PC = 0x1000;
    cpu.SP = 0x6000;

    cpu.DS = 0x2800;
    cpu.BX = 0x0400;
    cpu.SI = 0x003C;

    ModRegByteConstructor modReg;

    modReg.leftOp.archetype = OperandArchetype::Reg;
    modReg.leftOp.regData = wBX;

    modReg.rightOp.archetype = OperandArchetype::Mem;
    modReg.rightOp.memData.mode = modeBXpSI;
    modReg.rightOp.memData.dispSize = 2;
    modReg.rightOp.memData.dispValue = 0x0F62;

    mem[effectiveAddress++] = LEA_Gv_M;
    mem[effectiveAddress++] = modReg.MakeModByte();
    mem[effectiveAddress++] = 0x62;
    mem[effectiveAddress++] = 0x0F;
    mem[effectiveAddress++] = I8086_OpCodes_Main::HLT;

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(cpu.BX, 0x139E);
}

TEST_F(I8086_LOAD_Fixture, LES_Gv_Mp) {
    // given:
    cpu.PC = 0x1000;
    cpu.SP = 0x6000;

    cpu.DS = 0x2800;
    cpu.BX = 0x0400;
    cpu.SI = 0x003C;

    ModRegByteConstructor modReg;

    modReg.leftOp.archetype = OperandArchetype::Reg;
    modReg.leftOp.regData = wBX;

    modReg.rightOp.archetype = OperandArchetype::Mem;
    modReg.rightOp.memData.mode = modeBXpSI;
    modReg.rightOp.memData.dispSize = 2;
    modReg.rightOp.memData.dispValue = 0x0F62;

    mem[effectiveAddress++] = LES_Gv_Mp;
    mem[effectiveAddress++] = modReg.MakeModByte();
    mem[effectiveAddress++] = 0x62;
    mem[effectiveAddress++] = 0x0F;
    mem[effectiveAddress++] = I8086_OpCodes_Main::HLT;

    // Far pointer stored at DS:[BX+SI+0x0F62] == 0x2939E
    const DWORD farPointerAddress = EFFECTIVE_ADDRESS(0x0400 + 0x003C + 0x0F62, cpu.DS);
    cpu.Write<WORD>(farPointerAddress, 0x5678);     // offset -> BX
    cpu.Write<WORD>(farPointerAddress + 2, 0x1234); // segment -> ES

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(cpu.BX, 0x5678);
    EXPECT_EQ(cpu.ES, 0x1234);
}

TEST_F(I8086_LOAD_Fixture, LDS_Gv_Mp) {
    // given:
    cpu.PC = 0x1000;
    cpu.SP = 0x6000;

    cpu.DS = 0x2800;
    cpu.BX = 0x0400;
    cpu.SI = 0x003C;

    ModRegByteConstructor modReg;

    modReg.leftOp.archetype = OperandArchetype::Reg;
    modReg.leftOp.regData = wBX;

    modReg.rightOp.archetype = OperandArchetype::Mem;
    modReg.rightOp.memData.mode = modeBXpSI;
    modReg.rightOp.memData.dispSize = 2;
    modReg.rightOp.memData.dispValue = 0x0F62;

    mem[effectiveAddress++] = LDS_Gv_Mp;
    mem[effectiveAddress++] = modReg.MakeModByte();
    mem[effectiveAddress++] = 0x62;
    mem[effectiveAddress++] = 0x0F;
    mem[effectiveAddress++] = I8086_OpCodes_Main::HLT;

    // Far pointer stored at DS:[BX+SI+0x0F62] == 0x2939E
    const DWORD farPointerAddress = EFFECTIVE_ADDRESS(0x0400 + 0x003C + 0x0F62, cpu.DS);
    cpu.Write<WORD>(farPointerAddress, 0x5678);     // offset -> BX
    cpu.Write<WORD>(farPointerAddress + 2, 0x1234); // segment -> DS

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(cpu.BX, 0x5678);
    EXPECT_EQ(cpu.DS, 0x1234);
}

// LEA of [BP+SI+disp] returns the offset relative to SS, not DS
TEST_F(I8086_LOAD_Fixture, LEA_Gv_M_BPSI_UsesSS) {
    cpu.DS = 0x1234; // different low 16 bits of the segment base than SS
    cpu.SS = 0x2000;
    cpu.BP = 0x0020;
    cpu.SI = 0x0004;

    ModRegByteConstructor modReg;

    modReg.leftOp.archetype = OperandArchetype::Reg;
    modReg.leftOp.regData = wBX;

    modReg.rightOp.archetype = OperandArchetype::Mem;
    modReg.rightOp.memData.mode = modeBPpSI;
    modReg.rightOp.memData.dispSize = 2;
    modReg.rightOp.memData.dispValue = 0x0100;

    mem[effectiveAddress++] = LEA_Gv_M;
    mem[effectiveAddress++] = modReg.MakeModByte();
    mem[effectiveAddress++] = 0x00;
    mem[effectiveAddress++] = 0x01;
    mem[effectiveAddress++] = I8086_OpCodes_Main::HLT;

    cyclesPassed = cpu.RunUnpaced();

    EXPECT_EQ(cpu.BX, 0x0124); // BP + SI + disp16
}

// LES honours a segment override when reading the far pointer
TEST_F(I8086_LOAD_Fixture, LES_Gv_Mp_SegmentOverride) {
    cpu.DS = 0x2000;
    cpu.ES = 0x3000;
    cpu.BX = 0x0400;

    ModRegByteConstructor modReg;
    modReg.leftOp.archetype = OperandArchetype::Reg;
    modReg.leftOp.regData = wBX;
    modReg.rightOp.archetype = OperandArchetype::Mem;
    modReg.rightOp.memData.mode = modeBX;
    modReg.rightOp.memData.dispSize = 0;

    const DWORD esAddress = EFFECTIVE_ADDRESS(0x0400, cpu.ES);
    const DWORD dsAddress = EFFECTIVE_ADDRESS(0x0400, cpu.DS);
    cpu.Write<WORD>(esAddress, 0xCAFE);
    cpu.Write<WORD>(esAddress + 2, 0x1000);
    cpu.Write<WORD>(dsAddress, 0x0000);
    cpu.Write<WORD>(dsAddress + 2, 0x0000);

    mem[effectiveAddress++] = ES;
    mem[effectiveAddress++] = LES_Gv_Mp;
    mem[effectiveAddress++] = modReg.MakeModByte();
    mem[effectiveAddress++] = I8086_OpCodes_Main::HLT;

    cyclesPassed = cpu.RunUnpaced();

    EXPECT_EQ(cpu.BX, 0xCAFE);
    EXPECT_EQ(cpu.ES, 0x1000);
}
