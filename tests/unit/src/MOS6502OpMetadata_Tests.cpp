#include <gtest/gtest.h>

#include <fstream>
#include <set>
#include <string>

#include "MOS6502.h"
#include "MOS6502_OpCodes_Main.h"
#include "MOS6502_OpMetadata.h"
#include "MOS6502_OpMetadata_Main.h"

#ifndef RESIM_MOS6502_INSTRUCTIONS_MD
#error "RESIM_MOS6502_INSTRUCTIONS_MD must point to chips/MOS6502/INSTRUCTIONS_Main.MD"
#endif

namespace {

constexpr char CheckedPrefix[] = "- [x] ";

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

std::set<std::string> CheckedMnemonicsFromDocumentation() {
    std::set<std::string> mnemonics;
    std::ifstream doc(RESIM_MOS6502_INSTRUCTIONS_MD);
    std::string line;
    while (std::getline(doc, line)) {
        if (line.compare(0, sizeof(CheckedPrefix) - 1, CheckedPrefix) != 0)
            continue;
        const size_t begin = sizeof(CheckedPrefix) - 1;
        const size_t end = line.find(' ', begin);
        if (end == std::string::npos || end == begin)
            continue;
        mnemonics.insert(line.substr(begin, end - begin));
    }
    return mnemonics;
}

std::set<std::string> MnemonicsFromMetadata() {
    std::set<std::string> mnemonics;
    for (const MOS6502_OpMetadata &meta : MOS6502_OpMetadata_Main) {
        if (meta.mnemonic != nullptr)
            mnemonics.insert(meta.mnemonic);
    }
    return mnemonics;
}

}  // namespace

TEST(MOS6502OpMetadataUnit, TableHasExactly256Slots) {
    EXPECT_EQ(std::size(MOS6502_OpMetadata_Main), 256u);
}

TEST(MOS6502OpMetadataUnit, KnownOpcodesHaveExpectedValues) {
    EXPECT_EQ(MOS6502_OpCodes_Main::BRK_IMPL, 0x00);
    EXPECT_EQ(MOS6502_OpCodes_Main::ORA_INDX, 0x01);
    EXPECT_EQ(MOS6502_OpCodes_Main::ORA_ZP, 0x05);
    EXPECT_EQ(MOS6502_OpCodes_Main::PHP_IMPL, 0x08);
    EXPECT_EQ(MOS6502_OpCodes_Main::ASL_ACC, 0x0A);
    EXPECT_EQ(MOS6502_OpCodes_Main::ORA_ABS, 0x0D);
    EXPECT_EQ(MOS6502_OpCodes_Main::JSR_ABS, 0x20);
    EXPECT_EQ(MOS6502_OpCodes_Main::RTS_IMPL, 0x60);
}

TEST(MOS6502OpMetadataUnit, EveryLegalOpcodeHasCompleteMetadata) {
    for (size_t opcode = 0; opcode < 256; ++opcode) {
        const MOS6502_OpMetadata &meta = MOS6502_OpMetadata_Main[opcode];
        if (meta.mode == MOS6502_OpMode::Invalid) {
            EXPECT_EQ(meta.mnemonic, nullptr) << "opcode 0x" << std::hex << opcode;
            EXPECT_EQ(meta.bytes, 0u) << "opcode 0x" << std::hex << opcode;
            EXPECT_EQ(meta.baseCycles, 0u) << "opcode 0x" << std::hex << opcode;
            EXPECT_EQ(meta.pageCrossCycles, 0u) << "opcode 0x" << std::hex << opcode;
            EXPECT_EQ(meta.branchTakenCycles, 0u) << "opcode 0x" << std::hex << opcode;
            continue;
        }

        ASSERT_NE(meta.mnemonic, nullptr) << "opcode 0x" << std::hex << opcode;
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
    for (const MOS6502_OpMetadata &meta : MOS6502_OpMetadata_Main) {
        if (meta.mode == MOS6502_OpMode::Invalid)
            ++invalid;
        else
            ++legal;
    }

    EXPECT_EQ(legal, 151u);
    EXPECT_EQ(invalid, 105u);
}

TEST(MOS6502OpMetadataUnit, InvalidSlotsHaveNoMetadata) {
    for (const size_t opcode : {0x02u, 0x03u, 0x04u, 0xFFu}) {
        const MOS6502_OpMetadata &meta = MOS6502_OpMetadata_Main[opcode];
        EXPECT_EQ(meta.mode, MOS6502_OpMode::Invalid) << "opcode 0x" << std::hex << opcode;
        EXPECT_EQ(meta.mnemonic, nullptr) << "opcode 0x" << std::hex << opcode;
    }
}

TEST(MOS6502AddressingUnit, PageCrossDetectsOnlyUpperByteChange) {
    EXPECT_TRUE(IsPageCrossed(0x1100, 0x10FF));
    EXPECT_TRUE(IsPageCrossed(0x4001, 0x3FFE));
    EXPECT_FALSE(IsPageCrossed(0x12FF, 0x1200));
    EXPECT_FALSE(IsPageCrossed(0x100F, 0x1000));
}

TEST(MOS6502InstructionDocUnit, DocumentationFileIsAvailableAndNonEmpty) {
    std::ifstream doc(RESIM_MOS6502_INSTRUCTIONS_MD);
    ASSERT_TRUE(doc.is_open()) << RESIM_MOS6502_INSTRUCTIONS_MD;
    EXPECT_FALSE(CheckedMnemonicsFromDocumentation().empty());
}

TEST(MOS6502InstructionDocUnit, EveryCheckedMnemonicIsPresentInMetadata) {
    const auto checked = CheckedMnemonicsFromDocumentation();
    const auto generated = MnemonicsFromMetadata();
    ASSERT_FALSE(checked.empty());

    for (const auto &mnemonic : checked)
        EXPECT_EQ(generated.count(mnemonic), 1u) << mnemonic;
}

TEST(MOS6502InstructionDocUnit, CheckedCountMatchesDistinctMetadataMnemonics) {
    const auto checked = CheckedMnemonicsFromDocumentation();
    const auto generated = MnemonicsFromMetadata();
    ASSERT_FALSE(checked.empty());
    EXPECT_EQ(checked.size(), generated.size());
}

TEST(MOS6502InstructionDocUnit, NoMetadataMnemonicIsUnchecked) {
    const auto checked = CheckedMnemonicsFromDocumentation();
    const auto generated = MnemonicsFromMetadata();
    ASSERT_FALSE(generated.empty());

    for (const auto &mnemonic : generated)
        EXPECT_EQ(checked.count(mnemonic), 1u) << mnemonic;
}
