#include <cstdio>
#include <fstream>
#include <vector>

#include "bus.h"
#include "memory.h"
#include "MOS6502.h"

#ifndef KLAUS_TEST_BIN
#   define KLAUS_TEST_BIN "6502_functional_test.bin"
#endif

namespace {

constexpr WORD START_PC = 0x0400;
constexpr WORD SUCCESS_PC = 0x3469;
constexpr U32 MAX_STEPS = 200000000;

}  // namespace

int main() {
    std::ifstream file(KLAUS_TEST_BIN, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::printf("KLAUS FAIL: cannot open %s\n", KLAUS_TEST_BIN);
        return 2;
    }

    const auto fileSize = static_cast<std::size_t>(file.tellg());
    file.seekg(0);
    std::vector<char> image(fileSize);
    if (!file.read(image.data(), static_cast<std::streamsize>(image.size()))) {
        std::printf("KLAUS FAIL: cannot read %s\n", KLAUS_TEST_BIN);
        return 2;
    }

    Memory<WORD> mem(64 * 1024);
    mem.Reset();

    std::size_t bytes = image.size();
    if (!mem.SetMemory(image.data(), bytes, 0x0000) || bytes != image.size()) {
        std::printf("KLAUS FAIL: image does not fit 64 KiB\n");
        return 2;
    }

    Bus<WORD> bus;
    if (!bus.Attach(&mem, 0x0000, 0xFFFF)) {
        std::printf("KLAUS FAIL: cannot attach 64 KiB memory\n");
        return 2;
    }

    MOS6502 cpu;
    cpu.SetBusInstance(&bus);
    cpu.Reset();
    cpu.PC = START_PC;

    for (U32 steps = 0; steps < MAX_STEPS; ++steps) {
        const WORD previousPC = cpu.PC;
        const StepResult result = cpu.Step();

        if (result != StepResult::Ok) {
            std::printf("KLAUS FAIL: %s at PC=$%04X after %u steps\n",
                        StepResultToString(result), cpu.PC, steps + 1);
            return 1;
        }

        if (cpu.PC == previousPC) {
            if (cpu.PC == SUCCESS_PC) {
                std::printf("KLAUS SUCCESS: PC=$%04X, %u steps, %u cycles\n",
                            cpu.PC, steps + 1, cpu.cycles);
                return 0;
            }

            std::printf("KLAUS FAIL: trap at PC=$%04X after %u steps\n",
                        cpu.PC, steps + 1);
            return 1;
        }
    }

    std::printf("KLAUS FAIL: timeout at PC=$%04X after %u steps\n",
                cpu.PC, MAX_STEPS);
    return 1;
}
