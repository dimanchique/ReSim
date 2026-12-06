#include <gtest/gtest.h>
#include <array>
#include <string>
#include <algorithm>

// The generated opcode table is an X-macro list. Defining ADD_CALL as a
// stringifier lets us inspect it without building a CPU or a bus.
#define ADD_CALL(x) #x
static const std::array<const char*, 256> I8080OpNames = {
#include "I8080_OpCodesList_Main.h"
};
#undef ADD_CALL

TEST(OpCodesListUnit, TableHasExactly256Entries) {
    EXPECT_EQ(I8080OpNames.size(), 256u);
}

TEST(OpCodesListUnit, NoOpcodeIsLeftInvalid) {
    const auto it = std::find_if(I8080OpNames.begin(), I8080OpNames.end(),
                                 [](const char *n) { return std::string(n) == "INVALID_OP"; });
    EXPECT_EQ(it, I8080OpNames.end());
}

TEST(OpCodesListUnit, UndocumentedNopsAreMapped) {
    EXPECT_STREQ(I8080OpNames[0x08], "NOP_08");
    EXPECT_STREQ(I8080OpNames[0x10], "NOP_10");
    EXPECT_STREQ(I8080OpNames[0x18], "NOP_18");
    EXPECT_STREQ(I8080OpNames[0x20], "NOP_20");
    EXPECT_STREQ(I8080OpNames[0x28], "NOP_28");
    EXPECT_STREQ(I8080OpNames[0x30], "NOP_30");
    EXPECT_STREQ(I8080OpNames[0x38], "NOP_38");
}

TEST(OpCodesListUnit, UndocumentedAliasesAreMapped) {
    EXPECT_STREQ(I8080OpNames[0x76], "HLT");
    EXPECT_STREQ(I8080OpNames[0xCB], "JMP_CB");
    EXPECT_STREQ(I8080OpNames[0xD9], "RET_D9");
    EXPECT_STREQ(I8080OpNames[0xDD], "CALL_DD");
    EXPECT_STREQ(I8080OpNames[0xED], "CALL_ED");
    EXPECT_STREQ(I8080OpNames[0xFD], "CALL_FD");
}
