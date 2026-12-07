#include "I8080_TestingSuite.h"

class I8080_IOFixture : public I8080_TestFixture {};

class TestInputDevice : public IO_Device<WORD> {
public:
    void Write(WORD address, BYTE value) override {
        device_value = value;
    }

    BYTE Read(WORD address) const override {
        return device_value;
    }

    BYTE &operator[](WORD address) override {
        return device_value;
    }

    BYTE device_value = 0;
};

TEST_F(I8080_IOFixture, IN_CanReadValue) {
    cpu.A = 0;
    BYTE device_value = 0xDA;
    BYTE device_address = 0xAE;

    mem[0x0000] = IN;
    mem[0x0001] = device_address;
    mem[0x0002] = RET;

    TestInputDevice io_device;
    io_device.device_value = device_value;

    Bus<WORD> data_bus;
    cpu.SetDataBusInstance(&data_bus);
    data_bus.Attach(&io_device, device_address, device_address);

    cyclesExpected = 10;  // IN takes 10 T-states on the 8080

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(cpu.A, device_value);
    CheckCyclesCount();
}

TEST_F(I8080_IOFixture, OUT_CanWriteValue) {
    cpu.A = 0xDA;
    BYTE device_value = 0x00;
    BYTE device_address = 0xAE;

    mem[0x0000] = OUT;
    mem[0x0001] = device_address;
    mem[0x0002] = RET;

    TestInputDevice io_device;
    io_device.device_value = device_value;

    Bus<WORD> data_bus;
    cpu.SetDataBusInstance(&data_bus);
    data_bus.Attach(&io_device, device_address, device_address);

    cyclesExpected = 10;  // OUT takes 10 T-states on the 8080

    // when:
    cyclesPassed = cpu.RunUnpaced();

    // then:
    EXPECT_EQ(io_device.device_value, cpu.A);
    CheckCyclesCount();
}

TEST_F(I8080_IOFixture, IN_WithoutDataBus_ReturnsFF) {
    // A missing I/O bus must behave like an open bus, not dereference nullptr.
    cpu.SetDataBusInstance(nullptr);
    cpu.A = 0x00;

    mem[0x0000] = IN;
    mem[0x0001] = 0xAE;
    mem[0x0002] = RET;

    cyclesExpected = 10;
    cyclesPassed = cpu.RunUnpaced();

    EXPECT_EQ(cpu.A, 0xFF);
    CheckCyclesCount();
}

TEST_F(I8080_IOFixture, OUT_WithoutDataBus_IsNoOp) {
    // A missing I/O bus must not crash and must not change the accumulator.
    cpu.SetDataBusInstance(nullptr);
    cpu.A = 0xDA;

    mem[0x0000] = OUT;
    mem[0x0001] = 0xAE;
    mem[0x0002] = RET;

    cyclesExpected = 10;
    cyclesPassed = cpu.RunUnpaced();

    EXPECT_EQ(cpu.A, 0xDA);
    CheckCyclesCount();
}
