#include <gtest/gtest.h>

#include <array>
#include <set>
#include <string>

#include "MOS6502.h"

#define ADD_CALL(x) #x
static const std::array<const char *, 256> OpNames = {
#include "MOS6502_OpNames_Main.h"
};
#undef ADD_CALL

namespace {
size_t CountInvalidOps() {
    size_t count = 0;
    for (const char *name : OpNames)
        if (name != nullptr && std::string(name) == "INVALID_OP")
            ++count;
    return count;
}
}  // namespace

TEST(MOS6502OpCodesListIntegrityUnit, AllGeneratedSlotsAreNonEmptyStrings) {
    for (size_t i = 0; i < OpNames.size(); ++i) {
        ASSERT_NE(OpNames[i], nullptr) << "opcode 0x" << std::hex << i;
        EXPECT_GT(std::string(OpNames[i]).size(), 0u) << "opcode 0x" << std::hex << i;
    }
}

TEST(MOS6502OpCodesListIntegrityUnit, InvalidOpSlotCountMatchesCurrentGeneration) {
    // 151 legal + 105 invalid = 256 generated slots.
    EXPECT_EQ(CountInvalidOps(), 105u);
}

TEST(MOS6502OpCodesListIntegrityUnit, LegalOpcodesHaveUniqueNames) {
    std::set<std::string> legal;
    for (const char *name : OpNames) {
        if (name == nullptr || std::string(name) == "INVALID_OP")
            continue;
        EXPECT_EQ(legal.insert(name).second, true) << name;
    }
    EXPECT_EQ(legal.size(), 151u);
}

TEST(MOS6502OpCodesListIntegrityUnit, LastSlotIsDefinedAsInvalidOp) {
    // 0xFF used to be missing (out-of-bounds read in DecodeInstruction).
    ASSERT_NE(OpNames[255], nullptr);
    EXPECT_STREQ(OpNames[255], "INVALID_OP");
}

TEST(MOS6502OpCodesListIntegrityUnit, All256SlotsAreNonNull) {
    for (size_t i = 0; i < OpNames.size(); ++i)
        EXPECT_NE(OpNames[i], nullptr) << "opcode 0x" << std::hex << i;
}
