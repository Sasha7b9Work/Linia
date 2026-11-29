// Host-side mocks for the STM32-dependent parts of the firmware.
//
// The real HAL_PINS.cpp / Chips.cpp talk to STM32 registers, so they are NOT
// linked into the test binary. This header exposes the control surface that
// allows tests to drive pins and to inspect what the code under test did.
#pragma once

#include "defines.h"
#include "Hardware/HAL/HAL_PINS.h"

#include <string>
#include <vector>


namespace MockHAL
{
    // Forgets every pin state and every "previous state" value.
    void Reset();

    // Sets the level that PinIn::Get() will read for (port, pin).
    void SetPinState(Port::E port, Pin::E pin, bool value);

    // Returns the level currently reported by the mock for (port, pin).
    bool GetPinState(Port::E port, Pin::E pin);
}


namespace MockChips
{
    void Reset();

    int  WriteCount();
    uint LastValue();
    std::vector<uint> Values();
}


namespace MockSCPI
{
    void Reset();

    int Count();

    // Raw payload as it was passed to OPi5Plus::SCPI::SendString().
    std::string LastRaw();

    // Same payload with bit 7 cleared in every byte, i.e. the readable text.
    std::string LastPlain();

    std::vector<std::string> AllPlain();
}
