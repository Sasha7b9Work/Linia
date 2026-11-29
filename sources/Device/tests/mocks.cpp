// Mock implementations of the STM32-bound modules.
//
// This translation unit replaces the real HAL_PINS.cpp, Chips.cpp and the SCPI
// transport, so that Log and Commutator can be exercised on a PC.
#include "defines.h"
#include "Hardware/HAL/HAL_PINS.h"
#include "Device/Chips.h"
#include "Device/OPi5Plus/SCPI.h"
#include "mocks.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>


namespace
{
    typedef std::pair<std::uintptr_t, int> PinKey;

    // The real code stores a GPIO_TypeDef* in Pin::port. The mock stores a
    // fake, never dereferenced pointer derived from the port number, so that
    // (port, pin) can be used as a lookup key.
    void *PortKey(Port::E port)
    {
        return reinterpret_cast<void *>(static_cast<std::uintptr_t>(port) + 1);
    }


    PinKey MakeKey(const void *port, uint16 pin)
    {
        return PinKey(reinterpret_cast<std::uintptr_t>(port), static_cast<int>(pin));
    }


    std::map<PinKey, bool> &HardwareStates()
    {
        static std::map<PinKey, bool> states;

        return states;
    }


    std::map<PinKey, bool> &PreviousStates()
    {
        static std::map<PinKey, bool> states;

        return states;
    }


    std::vector<uint> &WrittenValues()
    {
        static std::vector<uint> values;

        return values;
    }


    std::vector<std::string> &SentMessages()
    {
        static std::vector<std::string> messages;

        return messages;
    }


    std::string Plain(const std::string &raw)
    {
        std::string result = raw;

        for (size_t i = 0; i < result.size(); i++)
        {
            result[i] = static_cast<char>(result[i] & 0x7F);
        }

        return result;
    }
}


//---------------------- HAL pins ----------------------

Pin::Pin(Port::E _port, Pin::E _pin, PinMode::E _mode)
{
    port = PortKey(_port);
    pin  = static_cast<uint16>(_pin);
    mode = _mode;
}


void PinIn::Init()
{
    PreviousStates()[MakeKey(port, pin)] = HardwareStates()[MakeKey(port, pin)];
}


bool PinIn::Get()
{
    const bool value = HardwareStates()[MakeKey(port, pin)];

    PreviousStates()[MakeKey(port, pin)] = value;

    return value;
}


bool PinIn::PrevState() const
{
    const std::map<PinKey, bool>::const_iterator it = PreviousStates().find(MakeKey(port, pin));

    return (it == PreviousStates().end()) ? false : it->second;
}


void PinOut::Init()
{
}


void PinOut::Set(bool /*value*/)
{
}


void PinOut::ToLow()
{
    Set(false);
}


void PinOut::ToHi()
{
    Set(true);
}


//---------------------- Chip / ChipREG ----------------------

void Chip::Init()
{
}


void Chip::WriteValue(uint value)
{
    buffer_value = value;

    WrittenValues().push_back(value);
}


void Chip::WriteValue()
{
}


void Chip::ToZero()
{
    buffer_value = 0;

    WrittenValues().push_back(0);
}


void Chip::WriteValueRAW(uint value)
{
    buffer_value = value;
}


ChipREG &ChipREG::Get(ChipREG::E /*type*/)
{
    // A single shared instance is enough: the tests only need the object that
    // Commutator::REG is bound to and the values written into it.
    static ChipREG instance(ChipREG::COMMUTATOR, 0, nullptr, nullptr, nullptr, false);

    return instance;
}


//---------------------- SCPI transport ----------------------

void OPi5Plus::SCPI::SendString(pchar str)
{
    SentMessages().push_back(str ? str : "");
}


void OPi5Plus::SCPI::SendFormat(pchar format, ...)
{
    char buffer[1024] = { 0 };

    std::va_list args;
    va_start(args, format);
    std::vsprintf(buffer, format, args);
    va_end(args);

    SendString(buffer);
}


void OPi5Plus::SCPI::Parse(pchar /*message*/)
{
}


//---------------------- control surface ----------------------

void MockHAL::Reset()
{
    HardwareStates().clear();
    PreviousStates().clear();
}


void MockHAL::SetPinState(Port::E port, Pin::E pin, bool value)
{
    HardwareStates()[MakeKey(PortKey(port), static_cast<uint16>(pin))] = value;
}


bool MockHAL::GetPinState(Port::E port, Pin::E pin)
{
    const std::map<PinKey, bool>::const_iterator it =
        HardwareStates().find(MakeKey(PortKey(port), static_cast<uint16>(pin)));

    return (it == HardwareStates().end()) ? false : it->second;
}


void MockChips::Reset()
{
    WrittenValues().clear();
}


int MockChips::WriteCount()
{
    return static_cast<int>(WrittenValues().size());
}


uint MockChips::LastValue()
{
    return WrittenValues().empty() ? 0u : WrittenValues().back();
}


std::vector<uint> MockChips::Values()
{
    return WrittenValues();
}


void MockSCPI::Reset()
{
    SentMessages().clear();
}


int MockSCPI::Count()
{
    return static_cast<int>(SentMessages().size());
}


std::string MockSCPI::LastRaw()
{
    return SentMessages().empty() ? std::string() : SentMessages().back();
}


std::string MockSCPI::LastPlain()
{
    return Plain(LastRaw());
}


std::vector<std::string> MockSCPI::AllPlain()
{
    std::vector<std::string> result;

    for (size_t i = 0; i < SentMessages().size(); i++)
    {
        result.push_back(Plain(SentMessages()[i]));
    }

    return result;
}
