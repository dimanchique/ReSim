#include <gtest/gtest.h>
#include <type_traits>

#include "core/types.h"

// Every emulator in the project indexes byte arrays with BYTE and keeps
// addresses / program counters in WORD. These widths are a hard assumption of
// the whole codebase (including the generated opcode tables), so pin them down.
TEST(CoreTypesUnit, UnsignedTypesHaveExpectedWidths) {
    EXPECT_EQ(sizeof(BYTE), 1u);
    EXPECT_EQ(sizeof(WORD), 2u);
    EXPECT_EQ(sizeof(DWORD), 4u);
    EXPECT_EQ(sizeof(QWORD), 8u);
    EXPECT_EQ(sizeof(U32), 4u);
}

TEST(CoreTypesUnit, SignedTypesMatchTheirUnsignedCounterparts) {
    EXPECT_EQ(sizeof(SBYTE), sizeof(BYTE));
    EXPECT_EQ(sizeof(SWORD), sizeof(WORD));
    EXPECT_EQ(sizeof(S32), sizeof(U32));
}

TEST(CoreTypesUnit, TypeSignednessMatchesNames) {
    EXPECT_TRUE(std::is_unsigned_v<BYTE>);
    EXPECT_TRUE(std::is_unsigned_v<WORD>);
    EXPECT_TRUE(std::is_unsigned_v<U32>);
    EXPECT_TRUE(std::is_signed_v<SBYTE>);
    EXPECT_TRUE(std::is_signed_v<SWORD>);
    EXPECT_TRUE(std::is_signed_v<S32>);
}

TEST(CoreTypesUnit, OperandSizeNamesMapToExpectedWidths) {
    // OperandSize is used to describe fetch widths in the CPU helpers.
    EXPECT_EQ(static_cast<int>(OperandSize::BYTE), 0);
    EXPECT_EQ(static_cast<int>(OperandSize::WORD), 1);
    EXPECT_EQ(static_cast<int>(OperandSize::DWORD), 3);
    EXPECT_EQ(static_cast<int>(OperandSize::QWORD), 4);
}
