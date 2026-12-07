#pragma once

#include "memory.h"
#include "bus.h"
#include "pacer.h"
#include "step_result.h"

#include <fstream>
#include <iostream>
#include <memory>

enum class RunMode {
    Paced,      // real-time throttling through the host Pacer
    Unpaced,    // run as fast as possible (tests, fast-forward)
};

/**
 * @class Compute
 * @brief Base class for CPU
 * @details Compute contains base functionality for each CPU: Run, Reset and Load ROM.
 * Class holds cycles counter and bus instance pointer
 */
template<typename BusWidth>
class Compute {
    public:

    Compute() = default;

    // A CPU holds non-owning bus pointers (and, for I8086, self-referential
    // segment pointers), so default copy/move is unsafe. Use an explicit
    // Clone()/save-state mechanism if snapshots are needed later.
    Compute(const Compute&) = delete;
    Compute& operator=(const Compute&) = delete;
    Compute(Compute&&) = delete;
    Compute& operator=(Compute&&) = delete;

    /**
     * @brief Load data into memory from a binary file
     * @param filename Path to the binary file.
     * @param memory Memory struct instance.
     * @return True if the load was successful, false otherwise.
     */
    virtual ~Compute() = default;

    bool LoadROM(const char *filename, Memory<BusWidth> &memory, const size_t& startAddress = 0) {
        size_t numBytesRead = 0;

        const char* data = ReadBinary(filename, numBytesRead);
        if (!data)
            return false;

        Reset();
        const bool setSuccess = memory.SetMemory(data, numBytesRead, startAddress);
        delete[] data;

        return setSuccess;
    }

    void SetBusInstance(Bus<BusWidth>* new_bus) { bus = new_bus; }

    /** @brief Memory bus currently attached to the CPU, or nullptr. */
    [[nodiscard]] Bus<BusWidth>* GetBusInstance() const { return bus; }

protected:

    /**
     * @brief CPU-specific execution loop.
     * @param mode Paced for real-time throttling, Unpaced for maximum speed.
     * @return Cycles count.
     */
    virtual U32 RunImpl(RunMode mode) = 0;

    /**
     * @brief Default clock frequency for this CPU model.
     */
    virtual double DefaultClockHz() const = 0;

    /**
     * @brief Ask the host pacer to wait for the cycles just emulated.
     * @details Does nothing when running unpaced or when no pacer is set.
     */
    void Pace(const U32 cycles) {
        if (pacer_)
            pacer_->Wait(cycles);
    }

    std::unique_ptr<Pacer> pacer_;

    /**
     * @brief Static function to read a binary file.
     * @param filename Path to the binary file.
     * @param [out] fileSize Number of bytes read.
     * @return Char pointer to data (or nullptr if any error).
     */
    static char* ReadBinary(const char *filename, size_t &fileSize) {
        std::ifstream file{filename, std::ios::binary | std::ios::ate};

        if (!file.is_open())
            return nullptr;

        fileSize = file.tellg();

        if (fileSize <= 0)
            return nullptr;

        char* const data = new char[fileSize];

        file.seekg(0, std::ios::beg);
        file.read(data, fileSize);

        return data;
    }

public:

    /**
     * @brief Resets CPU to its default values.
     */
    virtual void Reset() noexcept = 0;

    /**
     * @brief Run at the CPU's real-time pace.
     * @details Creates the default RealTimePacer on first use.
     * @return Cycles count.
     */
    U32 Run() { return Run(RunMode::Paced); }

    /**
     * @brief Run with the requested pacing mode.
     * @param mode Paced for real time, Unpaced for maximum speed.
     * @return Cycles count.
     */
    U32 Run(RunMode mode) {
        if (mode == RunMode::Paced) {
            if (!pacer_)
                pacer_ = std::make_unique<RealTimePacer>(DefaultClockHz());
            pacer_->Reset();
        }
        return RunImpl(mode);
    }

    /**
     * @brief Run as fast as possible, without sleep_for.
     * @return Cycles count.
     */
    U32 RunUnpaced() { return Run(RunMode::Unpaced); }

    /**
     * @brief Replace the host-side pacer (e.g. with a test/null pacer).
     */
    void SetPacer(std::unique_ptr<Pacer> pacer) {
        pacer_ = std::move(pacer);
    }

    /**
     * @brief Set the CPU clock used by the default real-time pacer.
     */
    void SetClockHz(const double hz) {
        pacer_ = std::make_unique<RealTimePacer>(hz);
    }

    /**
     * @brief CPU execution step function. Executes one instruction.
     * @return Execution result (Ok, InvalidOpcode, Trap or Stopped).
     */
    virtual StepResult Step() = 0;

    /**
     * @brief Stops execution
     */
    virtual void Stop() { stop_requested = true; };

protected:
    Bus<BusWidth>* bus = nullptr;
    bool stop_requested = false;

public:
    U32 cycles = 0;
};
