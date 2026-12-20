#include <gtest/gtest.h>
#include <initializer_list>

#include "I8086.h"
#include "I8086_TestHelpers.h"
#include "bus.h"
#include "memory.h"

// Minimal 8086 I/O space: a mock device is attached directly to the CPU with
// SetDataBusInstance(). Read/Write both remember the last port address touched so
// that word IN/OUT byte order can be verified.
class MockPorts : public IO_Device<WORD> {
public:
    BYTE data[256]{};
    mutable WORD lastRead = 0xFFFF;
    WORD lastWrite = 0xFFFF;
    BYTE lastWrittenValue = 0;

    BYTE Read(WORD address) const override {
        lastRead = address;
        return data[address & 0xFF];
    }

    void Write(WORD address, BYTE value) override {
        lastWrite = address;
        lastWrittenValue = value;
        data[address & 0xFF] = value;
    }

    BYTE &operator[](WORD address) override { return data[address & 0xFF]; }
};

class I8086_PortFixture : public testing::Test {
protected:
    Memory<DWORD> mem{1024 * 1024};
    I8086 cpu{};
    Bus<DWORD> bus{};
    MockPorts ports{};

    static constexpr WORD CODE_OFFSET = 0x1000;

    DWORD phys(WORD offset) const { return EFFECTIVE_ADDRESS(offset, cpu.CS); }

    void prepare() {
        cpu.CS = 0x1000;
        cpu.DS = 0x0000;
        cpu.SS = 0x0000;
        cpu.ES = 0x0000;
        cpu.PC = CODE_OFFSET;
        // Reset vector used by Run() is a real memory read.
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
        cpu.SetDataBusInstance(&ports);
    }

    void load(std::initializer_list<BYTE> bytes, WORD offset = CODE_OFFSET) {
        DWORD address = phys(offset);
        for (BYTE b : bytes) mem.Write(address++, b);
    }
};

TEST_F(I8086_PortFixture, IN_AL_Imm8_ReadsSelectedPort) {
    load({0xE4, 0x5A, 0xF4});  // IN AL, 0x5A ; HLT
    ports.data[0x5A] = 0x3C;

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.AL, 0x3C) << "IN AL,imm8 must place the port byte in AL";
    EXPECT_EQ(ports.lastRead, 0x005Au) << "the immediate is the port number";
}

TEST_F(I8086_PortFixture, IN_AX_Imm8_ReadsLowByteFirstFromConsecutivePorts) {
    load({0xE5, 0x20, 0xF4});  // IN AX, 0x20 ; HLT
    ports.data[0x20] = 0x34;
    ports.data[0x21] = 0x12;

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.AX, 0x1234) << "port 0x20 supplies AL, port 0x21 supplies AH";
    EXPECT_EQ(ports.lastRead, 0x0021u) << "the second (high) byte is read last";
}

TEST_F(I8086_PortFixture, IN_AL_DX_UsesDXAsPortNumber) {
    load({0xEC, 0xF4});  // IN AL, DX ; HLT
    cpu.DX = 0x0040;
    ports.data[0x40] = 0x91;

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.AL, 0x91);
    EXPECT_EQ(ports.lastRead, 0x0040u);
}

TEST_F(I8086_PortFixture, IN_AX_DX_UsesDXAndDXPlusOne) {
    load({0xED, 0xF4});  // IN AX, DX ; HLT
    cpu.DX = 0x0040;
    ports.data[0x40] = 0x78;
    ports.data[0x41] = 0x56;

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.AX, 0x5678) << "DX supplies the low byte, DX+1 the high byte";
    EXPECT_EQ(ports.lastRead, 0x0041u);
}

TEST_F(I8086_PortFixture, OUT_Imm8_AL_WritesSelectedPort) {
    load({0xE6, 0x60, 0xF4});  // OUT 0x60, AL ; HLT
    cpu.AL = 0x9A;

    cpu.RunUnpaced();

    EXPECT_EQ(ports.data[0x60], 0x9A) << "OUT imm8,AL must write AL to the port";
    EXPECT_EQ(ports.lastWrite, 0x0060u);
    EXPECT_EQ(ports.lastWrittenValue, 0x9A);
}

TEST_F(I8086_PortFixture, OUT_Imm8_AX_WritesLowByteFirst) {
    load({0xE7, 0x70, 0xF4});  // OUT 0x70, AX ; HLT
    cpu.AX = 0xBEEF;

    cpu.RunUnpaced();

    EXPECT_EQ(ports.data[0x70], 0xEF) << "AL goes to the first port";
    EXPECT_EQ(ports.data[0x71], 0xBE) << "AH goes to the next port";
    EXPECT_EQ(ports.lastWrite, 0x0071u);
}

TEST_F(I8086_PortFixture, OUT_DX_AL_UsesDXAsPortNumber) {
    load({0xEE, 0xF4});  // OUT DX, AL ; HLT
    cpu.DX = 0x0080;
    cpu.AL = 0x11;

    cpu.RunUnpaced();

    EXPECT_EQ(ports.data[0x80], 0x11);
    EXPECT_EQ(ports.lastWrite, 0x0080u);
}

TEST_F(I8086_PortFixture, OUT_DX_AX_UsesDXAndDXPlusOne) {
    load({0xEF, 0xF4});  // OUT DX, AX ; HLT
    cpu.DX = 0x0090;
    cpu.AX = 0x3344;

    cpu.RunUnpaced();

    EXPECT_EQ(ports.data[0x90], 0x44) << "AL goes to DX";
    EXPECT_EQ(ports.data[0x91], 0x33) << "AH goes to DX+1";
    EXPECT_EQ(ports.lastWrite, 0x0091u);
}

TEST_F(I8086_PortFixture, NoDevice_IN_ReturnsFF_AND_OUT_DoesNothing) {
    cpu.SetDataBusInstance(nullptr);
    cpu.AL = 0x33;
    load({0xE4, 0x10, 0xE6, 0x20, 0xF4});  // IN AL,0x10 ; OUT 0x20,AL ; HLT

    EXPECT_NO_THROW(cpu.RunUnpaced());

    EXPECT_EQ(cpu.AL, 0xFF) << "IN with no attached device must return 0xFF";
    EXPECT_EQ(ports.lastWrite, 0xFFFFu) << "OUT with no device must not reach a device";
    EXPECT_EQ(ports.data[0x20], 0x00);
}

TEST_F(I8086_PortFixture, IN_PreservesAllFlags) {
    load({0xE4, 0x5A, 0xF4});  // IN AL, 0x5A ; HLT
    ports.data[0x5A] = 0x00;
    cpu.Status.Value = 0x08FD;  // C,P,A,Z,S,O set, DF=0
    const WORD flagsBefore = cpu.Status.Value;

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.Status.Value, flagsBefore) << "IN must not modify flags";
}

TEST_F(I8086_PortFixture, OUT_PreservesAllFlags) {
    load({0xE6, 0x60, 0xF4});  // OUT 0x60, AL ; HLT
    cpu.AL = 0x77;
    cpu.Status.Value = 0x08FD;  // C,P,A,Z,S,O set, DF=0
    const WORD flagsBefore = cpu.Status.Value;

    cpu.RunUnpaced();

    EXPECT_EQ(cpu.Status.Value, flagsBefore) << "OUT must not modify flags";
}
