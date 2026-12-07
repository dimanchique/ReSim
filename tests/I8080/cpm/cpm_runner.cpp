/**
 * @file cpm_runner.cpp
 * @brief Minimal CP/M 2.2 BDOS host used to run 8080 test programs.
 *
 * The runner loads a .COM image at 0x0100, intercepts calls to address 0x0005
 * (the CP/M BDOS entry) and emulates the handful of console functions used by
 * the test programs:
 *
 *   C = 0  system reset (warm boot) -> stop
 *   C = 1  console input           -> return 0xFF
 *   C = 2  console output (E)      -> write byte
 *   C = 9  print '$'-terminated string at DE
 *
 * Everything else is ignored and returns A = 0. This is intentionally smaller
 * than the full CP/M application in applications/I8080/CP-M.
 *
 * --stats prints throughput counters to stderr; --histogram additionally
 * collects a dynamic opcode/category histogram. The histogram mode is slower,
 * so use --stats alone for MIPS measurements.
 */

#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "I8080.h"
#include "bus.h"
#include "memory.h"
#include "step_result.h"

namespace {

constexpr WORD kLoadAddress = 0x0100;
constexpr WORD kBdosAddress = 0x0005;
constexpr std::size_t kMemorySize = 64 * 1024;
constexpr std::size_t kMaxImageSize = kMemorySize - kLoadAddress;
constexpr std::uint64_t kDefaultMaxSteps = 10'000'000'000ull;

enum class OpCategory : std::uint8_t {
    Nop,
    Move,
    AluRegister,
    AluImmediate,
    LoadStore,
    Stack,
    Control,
    RotateFlag,
    IncDec16,
    IncDec8,
    Io,
    Other,
    Count
};

constexpr const char *kCategoryNames[] = {
    "nop/hlt",   "mov",     "alu-reg",   "alu-imm",  "load/store", "stack",
    "control",   "rot/flag", "inc/dec16", "inc/dec8", "io",         "other",
};

static_assert(std::size(kCategoryNames) == static_cast<std::size_t>(OpCategory::Count));

OpCategory Classify(const BYTE opcode) {
    if (opcode == 0x00 || opcode == 0x76)
        return OpCategory::Nop;

    if (opcode >= 0x40 && opcode <= 0x7F)
        return OpCategory::Move;

    if (opcode >= 0x80 && opcode <= 0xBF)
        return OpCategory::AluRegister;

    switch (opcode) {
        case 0xC6: case 0xCE: case 0xD6: case 0xDE:
        case 0xE6: case 0xEE: case 0xF6: case 0xFE:
            return OpCategory::AluImmediate;

        case 0x01: case 0x11: case 0x21: case 0x31:  // LXI
        case 0x02: case 0x12:                        // STAX
        case 0x0A: case 0x1A:                        // LDAX
        case 0x22: case 0x2A: case 0x32: case 0x3A:  // SHLD/LHLD/STA/LDA
        case 0x06: case 0x0E: case 0x16: case 0x1E:
        case 0x26: case 0x2E: case 0x36: case 0x3E:  // MVI
            return OpCategory::LoadStore;

        case 0x03: case 0x13: case 0x23: case 0x33:  // INX
        case 0x0B: case 0x1B: case 0x2B: case 0x3B:  // DCX
        case 0x09: case 0x19: case 0x29: case 0x39:  // DAD
            return OpCategory::IncDec16;

        case 0x04: case 0x0C: case 0x14: case 0x1C:
        case 0x24: case 0x2C: case 0x34: case 0x3C:  // INR
        case 0x05: case 0x0D: case 0x15: case 0x1D:
        case 0x25: case 0x2D: case 0x35: case 0x3D:  // DCR
            return OpCategory::IncDec8;

        case 0xC5: case 0xD5: case 0xE5: case 0xF5:  // PUSH
        case 0xC1: case 0xD1: case 0xE1: case 0xF1:  // POP
            return OpCategory::Stack;

        case 0xC9:                                    // RET
        case 0xC0: case 0xC8: case 0xD0: case 0xD8:
        case 0xE0: case 0xE8: case 0xF0: case 0xF8:  // conditional RET
        case 0xC2: case 0xC3: case 0xCA: case 0xD2: case 0xDA:
        case 0xE2: case 0xEA: case 0xF2: case 0xFA:  // JMP
        case 0xCD: case 0xC4: case 0xCC: case 0xD4: case 0xDC:
        case 0xE4: case 0xEC: case 0xF4: case 0xFC:  // CALL
        case 0xC7: case 0xCF: case 0xD7: case 0xDF:
        case 0xE7: case 0xEF: case 0xF7: case 0xFF:  // RST
        case 0xE9:                                    // PCHL
            return OpCategory::Control;

        case 0x07: case 0x0F: case 0x17: case 0x1F:  // rotates
        case 0x27: case 0x2F: case 0x37: case 0x3F:  // DAA/CMA/STC/CMC
            return OpCategory::RotateFlag;

        case 0xD3: case 0xDB:  // OUT/IN
            return OpCategory::Io;

        default:
            return OpCategory::Other;
    }
}

struct RunStats {
    std::uint64_t steps = 0;
    std::uint64_t cycles = 0;
    std::array<std::uint64_t, 256> opcodes{};
};

void PrintUsage(const char *program) {
    std::fprintf(stderr,
                 "usage: %s [--max-steps N] [--stats] [--histogram] <program.com>\n",
                 program);
}

/**
 * @brief Handle the currently pending BDOS call.
 * @return true when the program asked CP/M to terminate.
 */
bool HandleBdos(I8080 &cpu, Memory<WORD> &memory) {
    switch (cpu.C) {
        case 0:  // System reset / warm boot.
            return true;

        case 1:  // Console input. The test programs do not use interactive input.
            cpu.A = 0xFF;
            return false;

        case 2:  // Console output.
            if (cpu.E != 0)
                std::putchar(static_cast<char>(cpu.E));
            return false;

        case 9: {  // Print '$'-terminated string.
            WORD address = static_cast<WORD>((static_cast<WORD>(cpu.D) << 8) | cpu.E);
            for (;;) {
                const BYTE value = memory.Read(address);
                if (value == '$')
                    break;
                std::putchar(static_cast<char>(value));
                ++address;
            }
            return false;
        }

        default:
            // Unsupported BDOS function: behave like a successful no-op.
            cpu.A = 0;
            return false;
    }
}

bool LoadImage(const char *path, Memory<WORD> &memory) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        std::fprintf(stderr, "cannot open %s\n", path);
        return false;
    }

    const std::streampos end = file.tellg();
    if (end < 0 || static_cast<std::uint64_t>(end) > kMaxImageSize) {
        std::fprintf(stderr, "invalid or too large image: %s\n", path);
        return false;
    }
    const auto size = static_cast<std::size_t>(end);
    if (size == 0) {
        std::fprintf(stderr, "empty image: %s\n", path);
        return false;
    }

    std::vector<char> image(size);
    file.seekg(0, std::ios::beg);
    if (!file.read(image.data(), static_cast<std::streamsize>(size))) {
        std::fprintf(stderr, "cannot read %s\n", path);
        return false;
    }

    for (std::size_t i = 0; i < size; ++i)
        memory[static_cast<WORD>(kLoadAddress + i)] = static_cast<BYTE>(image[i]);
    return true;
}

void PrintHistogram(const RunStats &stats) {
    std::array<std::uint64_t, static_cast<std::size_t>(OpCategory::Count)> categories{};
    std::uint64_t total = 0;

    for (std::size_t opcode = 0; opcode < stats.opcodes.size(); ++opcode) {
        const std::uint64_t count = stats.opcodes[opcode];
        if (count == 0)
            continue;
        categories[static_cast<std::size_t>(Classify(static_cast<BYTE>(opcode)))] += count;
        total += count;
    }

    if (total == 0)
        return;

    std::fprintf(stderr, "[hist] categories:\n");
    for (std::size_t i = 0; i < categories.size(); ++i) {
        if (categories[i] == 0)
            continue;
        std::fprintf(stderr, "[hist]   %-10s %12llu  %6.2f%%\n", kCategoryNames[i],
                     static_cast<unsigned long long>(categories[i]),
                     100.0 * static_cast<double>(categories[i]) / static_cast<double>(total));
    }

    std::fprintf(stderr, "[hist] top opcodes:\n");
    std::array<bool, 256> used{};
    for (int rank = 0; rank < 12; ++rank) {
        std::size_t best = 0;
        std::uint64_t bestCount = 0;
        for (std::size_t opcode = 0; opcode < stats.opcodes.size(); ++opcode) {
            if (!used[opcode] && stats.opcodes[opcode] > bestCount) {
                best = opcode;
                bestCount = stats.opcodes[opcode];
            }
        }
        if (bestCount == 0)
            break;
        used[best] = true;
        std::fprintf(stderr, "[hist]   op %02X  %12llu  %6.2f%%\n",
                     static_cast<unsigned>(best),
                     static_cast<unsigned long long>(bestCount),
                     100.0 * static_cast<double>(bestCount) / static_cast<double>(total));
    }
}

void PrintStats(const RunStats &stats, const double seconds, const bool histogram) {
    const double mips = static_cast<double>(stats.steps) / seconds / 1e6;
    const double emulatedMhz = static_cast<double>(stats.cycles) / seconds / 1e6;
    const double guestCpi = stats.steps == 0 ? 0.0
                                             : static_cast<double>(stats.cycles) /
                                                   static_cast<double>(stats.steps);
    const double guestIpc = stats.cycles == 0 ? 0.0
                                              : static_cast<double>(stats.steps) /
                                                    static_cast<double>(stats.cycles);
    const double guestSecondsAt2MHz = static_cast<double>(stats.cycles) / 2e6;

    std::fprintf(stderr, "[stats] steps=%llu cycles=%llu elapsed=%.6f s\n",
                 static_cast<unsigned long long>(stats.steps),
                 static_cast<unsigned long long>(stats.cycles), seconds);
    std::fprintf(stderr,
                 "[stats] emulated=%.3f MIPS, %.3f MHz, guest CPI=%.3f, guest IPC=%.3f\n",
                 mips, emulatedMhz, guestCpi, guestIpc);
    std::fprintf(stderr, "[stats] guest runtime at 2 MHz=%.3f s\n", guestSecondsAt2MHz);

    if (histogram) {
        std::fprintf(stderr, "[stats] histogram mode adds instrumentation overhead\n");
        PrintHistogram(stats);
    }
}

template <bool CollectStats>
int Execute(I8080 &cpu, Memory<WORD> &memory, const std::uint64_t maxSteps,
            [[maybe_unused]] const bool histogram, RunStats &stats) {
    for (;;) {
        if (cpu.PC == 0x0000)
            break;  // CP/M warm boot.

        if (cpu.PC == kBdosAddress) {
            if (HandleBdos(cpu, memory))
                break;
            // Fall through: execute the RET at 0x0005.
        }

        StepResult result;
        if constexpr (CollectStats) {
            if (histogram)
                ++stats.opcodes[memory.Read(cpu.PC)];

            // cpu.cycles wraps as U32; the unsigned difference is still exact
            // because a single instruction is far below 2^32 cycles.
            const U32 before = cpu.cycles;
            result = cpu.Step();
            stats.cycles += cpu.cycles - before;
        } else {
            result = cpu.Step();
        }

        if (result != StepResult::Ok) {
            std::fflush(stdout);
            std::fprintf(stderr, "\n[stop result=%d PC=%04X after %llu steps]\n",
                         static_cast<int>(result), cpu.PC,
                         static_cast<unsigned long long>(stats.steps));
            return 1;
        }

        ++stats.steps;
        if (stats.steps > maxSteps) {
            std::fflush(stdout);
            std::fprintf(stderr, "\n[timeout PC=%04X after %llu steps]\n", cpu.PC,
                         static_cast<unsigned long long>(stats.steps));
            return 1;
        }
    }
    return 0;
}

int Run(const char *path, const std::uint64_t maxSteps, const bool printStats,
        const bool histogram) {
    Memory<WORD> memory(kMemorySize);
    Bus<WORD> bus;
    if (!bus.Attach(&memory, 0x0000, 0xFFFF)) {
        std::fprintf(stderr, "cannot attach 64 KiB memory\n");
        return 2;
    }

    if (!LoadImage(path, memory))
        return 2;

    // CP/M programs call the BDOS with CALL 5. Placing a RET at 5 lets the
    // normal CPU flow return to the caller after the host handled the call.
    memory[kBdosAddress] = 0xC9;  // RET

    I8080 cpu;
    cpu.SetBusInstance(&bus);
    cpu.Reset();
    cpu.PC = kLoadAddress;

    RunStats stats;
    const auto start = std::chrono::steady_clock::now();

    int status;
    if (printStats || histogram)
        status = Execute<true>(cpu, memory, maxSteps, histogram, stats);
    else
        status = Execute<false>(cpu, memory, maxSteps, histogram, stats);

    const auto end = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(end - start).count();

    std::fflush(stdout);
    if (printStats || histogram)
        PrintStats(stats, seconds, histogram);
    return status;
}

}  // namespace

int main(int argc, char **argv) {
    std::uint64_t maxSteps = kDefaultMaxSteps;
    const char *path = nullptr;
    bool stats = false;
    bool histogram = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--max-steps") {
            if (i + 1 >= argc) {
                PrintUsage(argv[0]);
                return 2;
            }
            char *end = nullptr;
            const unsigned long long value = std::strtoull(argv[++i], &end, 0);
            if (end == argv[i] || *end != '\0' || value == 0) {
                std::fprintf(stderr, "invalid --max-steps value: %s\n", argv[i]);
                return 2;
            }
            maxSteps = value;
        } else if (arg == "--stats") {
            stats = true;
        } else if (arg == "--histogram") {
            histogram = true;
        } else if (arg == "-h" || arg == "--help") {
            PrintUsage(argv[0]);
            return 0;
        } else if (path == nullptr) {
            path = argv[i];
        } else {
            PrintUsage(argv[0]);
            return 2;
        }
    }

    if (path == nullptr) {
        PrintUsage(argv[0]);
        return 2;
    }

    return Run(path, maxSteps, stats, histogram);
}
