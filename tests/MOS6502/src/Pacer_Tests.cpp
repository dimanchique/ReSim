#include "MOS6502_T_Tests.h"

#include <memory>
#include <vector>

namespace {

class RecordingPacer final : public Pacer {
public:
    void Reset() override { ++resetCount; }

    void Wait(const U32 cycles) override { waited.push_back(cycles); }

    std::vector<U32> waited;
    int resetCount = 0;
};

}  // namespace

class MOS6502_PacerFixture : public MOS6502_TestFixture {
public:
    void SetUp() override {
        MOS6502_TestFixture::SetUp();
        mem[effectiveAddress] = LDA_IM;
        mem[effectiveAddress + 1] = 0x01;
        mem[effectiveAddress + 2] = RTS_IMPL;
    }
};

TEST_F(MOS6502_PacerFixture, RunUnpacedDoesNotCallPacer) {
    auto pacer = std::make_unique<RecordingPacer>();
    auto* const recorder = pacer.get();
    cpu.SetPacer(std::move(pacer));

    cpu.RunUnpaced();

    EXPECT_TRUE(recorder->waited.empty());
}

TEST_F(MOS6502_PacerFixture, RunPacedResetsPacerAndWaitsForInstructionCycles) {
    auto pacer = std::make_unique<RecordingPacer>();
    auto* const recorder = pacer.get();
    cpu.SetPacer(std::move(pacer));

    cpu.Run();

    EXPECT_EQ(recorder->resetCount, 1);
    // Only the executed LDA is paced; the sentinel RTS fetch that terminates
    // Run() is not executed and must not consume real time.
    ASSERT_EQ(recorder->waited.size(), 1u);
    EXPECT_EQ(recorder->waited[0], 2u);
}
