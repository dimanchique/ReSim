#include <gtest/gtest.h>

#include <array>
#include <fstream>
#include <set>
#include <string>

#include "MOS6502.h"

#ifndef RESIM_MOS6502_INSTRUCTIONS_MD
#error "RESIM_MOS6502_INSTRUCTIONS_MD must point to chips/MOS6502/INSTRUCTIONS_Main.MD"
#endif

namespace {
constexpr size_t OpCodeCount = 256;
constexpr char CheckedPrefix[] = "- [x] ";
const char *const InvalidOp = "INVALID_OP";

#define ADD_CALL(x) #x
const std::array<const char *, OpCodeCount> OpNames = {
#include "MOS6502_OpNames_Main.h"
};
#undef ADD_CALL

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

std::set<std::string> MnemonicsFromGeneratedTable() {
    std::set<std::string> mnemonics;
    for (const char *name : OpNames) {
        if (name == nullptr || std::string(name) == InvalidOp)
            continue;
        const std::string entry(name);
        const size_t separator = entry.find('_');
        if (separator != std::string::npos)
            mnemonics.insert(entry.substr(0, separator));
    }
    return mnemonics;
}
}  // namespace

// Code generation uses the checked mnemonics in INSTRUCTIONS_Main.MD as a
// prefix filter over the enum in MOS6502_OpCodes_Main.h. These tests verify
// that contract by reading the documentation at the path supplied by CMake.
TEST(MOS6502InstructionDocUnit, DocumentationFileIsAvailableAndNonEmpty) {
    std::ifstream doc(RESIM_MOS6502_INSTRUCTIONS_MD);
    ASSERT_TRUE(doc.is_open()) << RESIM_MOS6502_INSTRUCTIONS_MD;
    EXPECT_FALSE(CheckedMnemonicsFromDocumentation().empty());
}

TEST(MOS6502InstructionDocUnit, EveryCheckedMnemonicIsPresentInGeneratedTable) {
    const auto checked = CheckedMnemonicsFromDocumentation();
    const auto generated = MnemonicsFromGeneratedTable();
    ASSERT_FALSE(checked.empty());

    for (const auto &mnemonic : checked)
        EXPECT_EQ(generated.count(mnemonic), 1u) << mnemonic;
}

TEST(MOS6502InstructionDocUnit, CheckedCountMatchesDistinctGeneratedMnemonics) {
    const auto checked = CheckedMnemonicsFromDocumentation();
    const auto generated = MnemonicsFromGeneratedTable();
    ASSERT_FALSE(checked.empty());
    EXPECT_EQ(checked.size(), generated.size());
}

TEST(MOS6502InstructionDocUnit, NoGeneratedMnemonicIsUnchecked) {
    const auto checked = CheckedMnemonicsFromDocumentation();
    const auto generated = MnemonicsFromGeneratedTable();
    ASSERT_FALSE(generated.empty());

    for (const auto &mnemonic : generated)
        EXPECT_EQ(checked.count(mnemonic), 1u) << mnemonic;
}
