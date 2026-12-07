#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "I8086.h"
#include "bus.h"
#include "memory.h"
#include "mooreader.h"

// SingleStepTests/8086 v2_minimal/core conformance runner.
//
// Each MOO test contains a randomized initial CPU/memory state, the raw
// instruction bytes, and the expected final registers/RAM captured from a real
// Intel P80C86A-2. We load the initial state, execute instructions until CS:IP
// reaches the recorded final address, and compare every defined register and
// every final RAM byte. The instruction queue is deliberately ignored: the spec
// allows final-state emulators to do so, and this core is not cycle-accurate.
namespace {

class MooRunner {
public:
    MooRunner() {
        bus_.Attach(&memory_, 0x0000, 0x000FFFFF);
        cpu_.SetBusInstance(&bus_);
    }

    struct Stats {
        std::uint64_t files = 0;
        std::uint64_t tests = 0;
        std::uint64_t failed = 0;
        std::uint64_t steps = 0;
        std::vector<std::string> firstFailures;
    };

    Stats RunDirectory(const std::filesystem::path& directory) {
        Stats stats;
        std::vector<std::filesystem::path> files;
        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (entry.is_regular_file() && entry.path().extension() == ".MOO")
                files.push_back(entry.path());
        }
        std::sort(files.begin(), files.end());
        if (files.empty())
            throw std::runtime_error("no .MOO files in " + directory.string());

        for (const auto& file : files) {
            ++stats.files;
            Moo::Reader reader;
            reader.AddFromFile(file.string());
            for (const auto& test : reader) {
                ++stats.tests;
                std::string error;
                try {
                    if (!RunTest(test, error))
                        ++stats.failed;
                } catch (const std::exception& exception) {
                    error = std::string("exception: ") + exception.what();
                    ++stats.failed;
                }
                stats.steps += lastSteps_;
                if (!error.empty() && stats.firstFailures.size() < 200) {
                    std::ostringstream message;
                    message << file.filename().string() << " test " << test.index
                            << " (" << test.name << "): " << error;
                    stats.firstFailures.push_back(message.str());
                }
            }
        }
        return stats;
    }

private:
    static WORD GetRegister(const I8086& cpu, const Moo::REG16 reg) {
        switch (reg) {
            case Moo::REG16::AX: return cpu.AX;
            case Moo::REG16::BX: return cpu.BX;
            case Moo::REG16::CX: return cpu.CX;
            case Moo::REG16::DX: return cpu.DX;
            case Moo::REG16::CS: return cpu.CS;
            case Moo::REG16::SS: return cpu.SS;
            case Moo::REG16::DS: return cpu.DS;
            case Moo::REG16::ES: return cpu.ES;
            case Moo::REG16::SP: return cpu.SP;
            case Moo::REG16::BP: return cpu.BP;
            case Moo::REG16::SI: return cpu.SI;
            case Moo::REG16::DI: return cpu.DI;
            case Moo::REG16::IP: return cpu.PC;
            case Moo::REG16::FLAGS: return cpu.Status.Value;
            default: return 0;
        }
    }

    static void SetRegister(I8086& cpu, const Moo::REG16 reg, const WORD value) {
        switch (reg) {
            case Moo::REG16::AX: cpu.AX = value; break;
            case Moo::REG16::BX: cpu.BX = value; break;
            case Moo::REG16::CX: cpu.CX = value; break;
            case Moo::REG16::DX: cpu.DX = value; break;
            case Moo::REG16::CS: cpu.CS = value; break;
            case Moo::REG16::SS: cpu.SS = value; break;
            case Moo::REG16::DS: cpu.DS = value; break;
            case Moo::REG16::ES: cpu.ES = value; break;
            case Moo::REG16::SP: cpu.SP = value; break;
            case Moo::REG16::BP: cpu.BP = value; break;
            case Moo::REG16::SI: cpu.SI = value; break;
            case Moo::REG16::DI: cpu.DI = value; break;
            case Moo::REG16::IP: cpu.PC = value; break;
            case Moo::REG16::FLAGS: cpu.Status.Value = value; break;
            default: break;
        }
    }

    bool RunTest(const Moo::Reader::Test& test, std::string& error) {
        lastSteps_ = 0;
        memory_.Reset();
        cpu_.Reset();

        for (const auto& entry : test.init_state.ram)
            memory_.Write(entry.address & I8086_PHYSICAL_ADDRESS_MASK, entry.value);

        // v2_minimal/core always records the full register file.
        for (const auto reg : Moo::REG16Range())
            SetRegister(cpu_, reg, test.GetInitialRegister(reg));

        const WORD finalIp = test.GetFinalRegister(Moo::REG16::IP, false);
        const WORD finalCs = test.GetFinalRegister(Moo::REG16::CS, false);

        constexpr int MAX_STEPS = 64;
        for (int step = 0; step < MAX_STEPS; ++step) {
            const StepResult result = cpu_.Step();
            ++lastSteps_;
            if (result != StepResult::Ok) {
                std::ostringstream stream;
                stream << "step returned " << static_cast<int>(result) << " at CS:IP "
                       << std::hex << cpu_.CS << ':' << cpu_.PC;
                error = stream.str();
                return false;
            }
            if (cpu_.PC == finalIp && cpu_.CS == finalCs)
                break;
        }

        if (cpu_.PC != finalIp || cpu_.CS != finalCs) {
            std::ostringstream stream;
            stream << "did not reach final CS:IP " << std::hex << finalCs << ':' << finalIp
                   << " (stuck at " << cpu_.CS << ':' << cpu_.PC << ')';
            error = stream.str();
            return false;
        }

        for (const auto reg : Moo::REG16Range()) {
            const WORD expectedRaw = test.GetFinalRegister(reg, false);
            const WORD mask = test.final_state.masks.HasRegister(reg)
                              ? test.final_state.masks.GetRegister(reg)
                              : 0xFFFF;
            const WORD actual = GetRegister(cpu_, reg);
            if ((actual & mask) != (expectedRaw & mask)) {
                std::ostringstream stream;
                stream << Moo::GetRegister16Name(reg) << " expected " << std::hex
                       << (expectedRaw & mask) << " got " << (actual & mask)
                       << " (mask " << mask << ')';
                error = stream.str();
                return false;
            }
        }

        for (const auto& entry : test.final_state.ram) {
            const DWORD address = entry.address & I8086_PHYSICAL_ADDRESS_MASK;
            // FLAGS pushed by an exception are architecturally undefined. The
            // MOO EXCP chunk records their address; do not require a particular
            // value there, but still verify IP/CS and the rest of the frame.
            if (test.has_exception) {
                const DWORD flagsAddress = test.exception.flag_addr & I8086_PHYSICAL_ADDRESS_MASK;
                if (address == flagsAddress || address == ((flagsAddress + 1) & I8086_PHYSICAL_ADDRESS_MASK))
                    continue;
            }
            const BYTE actual = memory_.Read(address);
            if (actual != entry.value) {
                std::ostringstream stream;
                stream << "RAM[" << std::hex << address << "] expected "
                       << static_cast<int>(entry.value) << " got " << static_cast<int>(actual);
                error = stream.str();
                return false;
            }
        }

        return true;
    }

    Memory<DWORD> memory_{1024 * 1024};
    Bus<DWORD> bus_{};
    I8086 cpu_{};
    int lastSteps_ = 0;
};

}  // namespace

TEST(I8086MooCore, MinimalCore) {
    const std::filesystem::path directory(MOO_TEST_DIR);
    MooRunner runner;
    const MooRunner::Stats stats = runner.RunDirectory(directory);

    std::cout << "MOO core: " << stats.files << " files, " << stats.tests
              << " tests, " << stats.failed << " failed, " << stats.steps
              << " instruction steps\n";
    for (const auto& failure : stats.firstFailures)
        std::cerr << "FAIL " << failure << '\n';

    EXPECT_GT(stats.files, 300u);
    EXPECT_GT(stats.tests, 6000u);
    EXPECT_EQ(stats.failed, 0u);
}
