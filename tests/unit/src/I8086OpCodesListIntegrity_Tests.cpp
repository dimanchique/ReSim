#include <gtest/gtest.h>

#include <array>
#include <iomanip>
#include <set>
#include <string>

#include "I8086_OpCodes_Main.h"

// The generated file is a list of entries; with ADD_CALL(x) #x it becomes a
// list of readable handler names, mirroring the MOS6502 integrity test style.
#define ADD_CALL(x) #x
static const std::array<const char *, 256> I8086OpNames = {
#include "I8086_OpCodesList_Main.h"
};
#undef ADD_CALL

namespace {
bool IsInvalidOp(const char *name) {
    return name == nullptr || std::string(name) == "INVALID_OP";
}
}  // namespace

// These static assertions catch a declared enum value being moved or removed
// independently of the generated table.
static_assert(I8086_OpCodes_Main::GRP1_Eb_Ib == 0x80, "0x80 must be GRP1_Eb_Ib");
static_assert(I8086_OpCodes_Main::GRP1_Ev_Iv == 0x81, "0x81 must be GRP1_Ev_Iv");
static_assert(I8086_OpCodes_Main::GRP1_Ev_Ib == 0x83, "0x83 must be GRP1_Ev_Ib");
static_assert(I8086_OpCodes_Main::CMPSB == 0xA6, "0xA6 must be CMPSB");
static_assert(I8086_OpCodes_Main::ESC_D8 == 0xD8, "0xD8 must be ESC_D8");
static_assert(I8086_OpCodes_Main::ESC_DF == 0xDF, "0xDF must be ESC_DF");
static_assert(I8086_OpCodes_Main::IN_AL_Ib == 0xE4, "0xE4 must be IN_AL_Ib");
static_assert(I8086_OpCodes_Main::OUT_DX_AX == 0xEF, "0xEF must be OUT_DX_AX");
static_assert(I8086_OpCodes_Main::LOCK == 0xF0, "0xF0 must be LOCK");
static_assert(I8086_OpCodes_Main::REPNZ == 0xF2, "0xF2 must be REPNZ");
static_assert(I8086_OpCodes_Main::REPZ == 0xF3, "0xF3 must be REPZ");

TEST(I8086OpCodesListIntegrityUnit, GeneratedTableHasExactly256PopulatedSlots) {
    // The array is explicitly sized at 256, so an over-long generated table
    // fails to compile; the loop catches a table that got shorter.
    for (size_t i = 0; i < I8086OpNames.size(); ++i) {
        ASSERT_NE(I8086OpNames[i], nullptr) << "opcode 0x" << std::hex << i;
        EXPECT_GT(std::string(I8086OpNames[i]).size(), 0u) << "opcode 0x" << std::hex << i;
    }
}

TEST(I8086OpCodesListIntegrityUnit, Group1ImmediateOpcodesAreRealHandlers) {
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::GRP1_Eb_Ib], "GRP1_Eb_Ib");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::GRP1_Ev_Iv], "GRP1_Ev_Iv");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::GRP1_Ev_Ib], "GRP1_Ev_Ib");

    // Regression: a commented-out "GRP1_Eb_Ib = 0x82" line used to overwrite
    // 0x80 and leave 0x83 empty. 0x82 is an undocumented alias and stays
    // unmapped.
    EXPECT_STREQ(I8086OpNames[0x82], "INVALID_OP");
}

TEST(I8086OpCodesListIntegrityUnit, TwoByteImmediateAndReturnOpcodesAreMapped) {
    // Group immediates plus the RET/RETF imm16 forms and INT ib.
    EXPECT_FALSE(IsInvalidOp(I8086OpNames[0x80]));
    EXPECT_FALSE(IsInvalidOp(I8086OpNames[0x81]));
    EXPECT_FALSE(IsInvalidOp(I8086OpNames[0x83]));
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::RET_Iw], "RET_Iw");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::RETF_Iw], "RETF_Iw");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::INT_Ib], "INT_Ib");
}

TEST(I8086OpCodesListIntegrityUnit, ReturnAndInterruptOpcodesAreMapped) {
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::RET], "RET");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::RETF], "RETF");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::INT_3], "INT_3");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::INTO], "INTO");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::IRET], "IRET");
}

TEST(I8086OpCodesListIntegrityUnit, NoLegalNameWasOverwrittenOrDuplicated) {
    std::set<std::string> legal;
    for (const char *name : I8086OpNames) {
        if (IsInvalidOp(name))
            continue;
        EXPECT_EQ(legal.insert(name).second, true)
            << "duplicate opcode handler name " << name;
    }
    EXPECT_EQ(legal.count("GRP1_Eb_Ib"), 1u);
    EXPECT_EQ(legal.count("GRP1_Ev_Ib"), 1u);
}

TEST(I8086OpCodesListIntegrityUnit, PrimitiveStringOpcodesAreMapped) {
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::CMPSB], "CMPSB");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::CMPSW], "CMPSW");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::STOSB], "STOSB");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::STOSW], "STOSW");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::LODSB], "LODSB");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::LODSW], "LODSW");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::SCASB], "SCASB");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::SCASW], "SCASW");
}

TEST(I8086OpCodesListIntegrityUnit, PortAndPrefixOpcodesAreMapped) {
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::IN_AL_Ib], "IN_AL_Ib");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::IN_AX_Ib], "IN_AX_Ib");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::IN_AL_DX], "IN_AL_DX");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::IN_AX_DX], "IN_AX_DX");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::OUT_Ib_AL], "OUT_Ib_AL");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::OUT_Ib_AX], "OUT_Ib_AX");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::OUT_DX_AL], "OUT_DX_AL");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::OUT_DX_AX], "OUT_DX_AX");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::LOCK], "LOCK");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::REPNZ], "REPNZ");
    EXPECT_STREQ(I8086OpNames[I8086_OpCodes_Main::REPZ], "REPZ");
}

TEST(I8086OpCodesListIntegrityUnit, EscapeOpcodesAreMapped) {
    const char *expected[] = {
        "ESC_D8", "ESC_D9", "ESC_DA", "ESC_DB",
        "ESC_DC", "ESC_DD", "ESC_DE", "ESC_DF",
    };
    for (size_t i = 0; i < 8; ++i)
        EXPECT_STREQ(I8086OpNames[0xD8 + i], expected[i]);
}
