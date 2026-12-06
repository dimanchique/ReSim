#include <gtest/gtest.h>

#include <array>
#include <iomanip>
#include <string>

#include "MOS6502_OpMetadata.h"
#include "MOS6502_OpMetadata_Main.h"

namespace {

#define ADD_CALL(x) #x
constexpr std::array<const char *, 256> OpNames = {
#include "MOS6502_OpNames_Main.h"
};
#undef ADD_CALL

const char *InvalidOp = "INVALID_OP";

BYTE BytesForMode(const MOS6502_OpMode mode) {
    switch (mode) {
        case MOS6502_OpMode::Implied:
        case MOS6502_OpMode::Accumulator:
            return 1;
        case MOS6502_OpMode::Immediate:
        case MOS6502_OpMode::ZeroPage:
        case MOS6502_OpMode::ZeroPage_X:
        case MOS6502_OpMode::ZeroPage_Y:
        case MOS6502_OpMode::Indirect_X:
        case MOS6502_OpMode::Indirect_Y:
        case MOS6502_OpMode::Relative:
            return 2;
        case MOS6502_OpMode::Absolute:
        case MOS6502_OpMode::Absolute_X:
        case MOS6502_OpMode::Absolute_Y:
        case MOS6502_OpMode::Indirect:
            return 3;
        case MOS6502_OpMode::Invalid:
            return 0;
    }
    return 0;
}

std::string MnemonicFromTable(const char *name) {
    const std::string entry(name);
    const size_t separator = entry.find('_');
    return separator == std::string::npos ? entry : entry.substr(0, separator);
}

}  // namespace

TEST(MOS6502OpMetadataUnit, TableAndMetadataHave256Slots) {
    EXPECT_EQ(OpNames.size(), 256u);
    EXPECT_EQ(std::size(MOS6502_OpMetadata_Main), 256u);
}

TEST(MOS6502OpMetadataUnit, EveryLegalOpcodeHasCompleteMetadata) {
    for (size_t opcode = 0; opcode < 256; ++opcode) {
        const char *name = OpNames[opcode];
        ASSERT_NE(name, nullptr) << "opcode 0x" << std::hex << opcode;

        const MOS6502_OpMetadata &meta = MOS6502_OpMetadata_Main[opcode];
        if (std::string(name) == InvalidOp) {
            EXPECT_EQ(meta.mode, MOS6502_OpMode::Invalid) << "opcode 0x" << std::hex << opcode;
            EXPECT_EQ(meta.mnemonic, nullptr) << "opcode 0x" << std::hex << opcode;
            EXPECT_EQ(meta.bytes, 0u);
            EXPECT_EQ(meta.baseCycles, 0u);
            EXPECT_EQ(meta.pageCrossCycles, 0u);
            EXPECT_EQ(meta.branchTakenCycles, 0u);
            continue;
        }

        EXPECT_NE(meta.mode, MOS6502_OpMode::Invalid) << "opcode 0x" << std::hex << opcode;
        ASSERT_NE(meta.mnemonic, nullptr) << "opcode 0x" << std::hex << opcode;
        EXPECT_EQ(meta.mnemonic, MnemonicFromTable(name)) << "opcode 0x" << std::hex << opcode;
        EXPECT_EQ(meta.bytes, BytesForMode(meta.mode)) << "opcode 0x" << std::hex << opcode;
        EXPECT_GT(meta.baseCycles, 0u) << "opcode 0x" << std::hex << opcode;
        EXPECT_LE(meta.pageCrossCycles, 1u) << "opcode 0x" << std::hex << opcode;
        EXPECT_LE(meta.branchTakenCycles, 1u) << "opcode 0x" << std::hex << opcode;

        if (meta.pageCrossCycles != 0) {
            EXPECT_TRUE(meta.mode == MOS6502_OpMode::Absolute_X ||
                        meta.mode == MOS6502_OpMode::Absolute_Y ||
                        meta.mode == MOS6502_OpMode::Indirect_Y ||
                        meta.mode == MOS6502_OpMode::Relative)
                    << "opcode 0x" << std::hex << opcode;
        }
        EXPECT_EQ(meta.branchTakenCycles,
                  meta.mode == MOS6502_OpMode::Relative ? 1u : 0u)
                << "opcode 0x" << std::hex << opcode;
    }
}

TEST(MOS6502OpMetadataUnit, LegalAndInvalidSlotCountsMatch) {
    size_t legal = 0;
    size_t invalid = 0;
    for (const char *name : OpNames) {
        ASSERT_NE(name, nullptr);
        if (std::string(name) == InvalidOp)
            ++invalid;
        else
            ++legal;
    }

    EXPECT_EQ(legal, 151u);
    EXPECT_EQ(invalid, 105u);
}
