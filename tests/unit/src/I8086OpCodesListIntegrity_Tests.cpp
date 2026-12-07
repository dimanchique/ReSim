#include <gtest/gtest.h>

#include <set>
#include <string>

#include "I8086_OpCodes_Main.h"
#include "I8086_OpMetadata_Main.h"

// The generated metadata table is the stable, symbol-free view of the opcode
// map. It is used here instead of including the dispatch table, which would
// require every operation handler to be declared.
namespace {

const I8086_OpMetadata &Slot(const size_t opcode) {
    return I8086_OpMetadata_Main[opcode];
}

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
    for (size_t i = 0; i < 256; ++i) {
        ASSERT_NE(Slot(i).name, nullptr) << "opcode 0x" << std::hex << i;
        EXPECT_GT(std::string(Slot(i).name).size(), 0u) << "opcode 0x" << std::hex << i;
    }
}

TEST(I8086OpCodesListIntegrityUnit, Group1ImmediateOpcodesAreMapped) {
    EXPECT_STREQ(Slot(0x80).name, "GRP1_Eb_Ib");
    EXPECT_STREQ(Slot(0x81).name, "GRP1_Ev_Iv");
    EXPECT_STREQ(Slot(0x83).name, "GRP1_Ev_Ib");

    // 0x82 is an 8086 alias of the 0x80 group-1 byte form.
    EXPECT_STREQ(Slot(0x82).name, "GRP1_Eb_Ib_82");
    EXPECT_TRUE(Slot(0x82).undocumented);
}

TEST(I8086OpCodesListIntegrityUnit, TwoByteImmediateAndReturnOpcodesAreMapped) {
    EXPECT_FALSE(IsInvalidOp(Slot(0x80).name));
    EXPECT_FALSE(IsInvalidOp(Slot(0x81).name));
    EXPECT_FALSE(IsInvalidOp(Slot(0x83).name));
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::RET_Iw).name, "RET_Iw");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::RETF_Iw).name, "RETF_Iw");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::INT_Ib).name, "INT_Ib");
}

TEST(I8086OpCodesListIntegrityUnit, ReturnAndInterruptOpcodesAreMapped) {
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::RET).name, "RET");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::RETF).name, "RETF");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::INT_3).name, "INT_3");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::INTO).name, "INTO");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::IRET).name, "IRET");
}

TEST(I8086OpCodesListIntegrityUnit, NoLegalNameWasOverwrittenOrDuplicated) {
    std::set<std::string> legal;
    for (size_t i = 0; i < 256; ++i) {
        const char *name = Slot(i).name;
        if (IsInvalidOp(name))
            continue;
        EXPECT_EQ(legal.insert(name).second, true)
            << "duplicate opcode name " << name;
    }
    EXPECT_EQ(legal.count("GRP1_Eb_Ib"), 1u);
    EXPECT_EQ(legal.count("GRP1_Ev_Ib"), 1u);
}

TEST(I8086OpCodesListIntegrityUnit, PrimitiveStringOpcodesAreMapped) {
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::CMPSB).name, "CMPSB");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::CMPSW).name, "CMPSW");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::STOSB).name, "STOSB");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::STOSW).name, "STOSW");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::LODSB).name, "LODSB");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::LODSW).name, "LODSW");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::SCASB).name, "SCASB");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::SCASW).name, "SCASW");
}

TEST(I8086OpCodesListIntegrityUnit, PortAndPrefixOpcodesAreMapped) {
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::IN_AL_Ib).name, "IN_AL_Ib");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::IN_AX_Ib).name, "IN_AX_Ib");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::IN_AL_DX).name, "IN_AL_DX");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::IN_AX_DX).name, "IN_AX_DX");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::OUT_Ib_AL).name, "OUT_Ib_AL");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::OUT_Ib_AX).name, "OUT_Ib_AX");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::OUT_DX_AL).name, "OUT_DX_AL");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::OUT_DX_AX).name, "OUT_DX_AX");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::LOCK).name, "LOCK");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::REPNZ).name, "REPNZ");
    EXPECT_STREQ(Slot(I8086_OpCodes_Main::REPZ).name, "REPZ");
}

TEST(I8086OpCodesListIntegrityUnit, EscapeOpcodesAreMapped) {
    const char *expected[] = {
        "ESC_D8", "ESC_D9", "ESC_DA", "ESC_DB",
        "ESC_DC", "ESC_DD", "ESC_DE", "ESC_DF",
    };
    for (size_t i = 0; i < 8; ++i)
        EXPECT_STREQ(Slot(0xD8 + i).name, expected[i]);
}
