#include "I8080_TestingSuite.h"

using namespace ReSimFunctionLibrary::DataManipulation;

class I8080_SHLDFixture : public I8080_TestFixture {
public:
    void SHLD_CanStoreHL(const WORD registerValue, const WORD memoryAddress) {
        // given:
        putLIWordToTwoBytes(registerValue, cpu.H, cpu.L);
        mem[0x0000] = SHLD;
        mem[0x0001] = memoryAddress & 0xFF;
        mem[0x0002] = (memoryAddress >> 8) & 0xFF;
        mem[0x0003] = RET;

        cyclesExpected = 16;

        // when:
        cyclesPassed = cpu.RunUnpaced();

        // then:
        EXPECT_EQ(mem[memoryAddress], cpu.L);
        EXPECT_EQ(mem[memoryAddress+1], cpu.H);
        CheckCyclesCount();
    }
};

TEST_F(I8080_SHLDFixture, SHLD_CanStoreHL_1) {
    SHLD_CanStoreHL(0x2233, 0x1234);
}

TEST_F(I8080_SHLDFixture, SHLD_CanStoreHL_2) {
    SHLD_CanStoreHL(0xAE29, 0x010A);
}
