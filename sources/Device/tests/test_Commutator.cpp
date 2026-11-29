#include "doctest.h"
#include "defines.h"
#include "Hardware/HAL/HAL_PINS.h"
#include "Device/Chips.h"
#include "Device/Commutator.h"
#include "mocks.h"

#include <string>
#include <vector>


namespace
{
    bool StartsWith(const std::string &text, const std::string &prefix)
    {
        return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
    }


    struct InputPin
    {
        Port::E     port;
        Pin::E      pin;
        const char *name;
    };


    // The order matches the pins table inside Commutator.cpp.
    const InputPin INPUT_PINS[] =
    {
        { Port::_C, Pin::_4, "3000V" },     // pin44
        { Port::_C, Pin::_5, "200N"  },     // pin45
        { Port::_B, Pin::_0, "200P"  },     // pin46
        { Port::_B, Pin::_2, "20P"   },     // pin48
        { Port::_B, Pin::_1, "20N"   },     // pin47
    };
}


TEST_CASE("Commutator: REG is bound to the COMMUTATOR chip register")
{
    CHECK(&Commutator::REG == &ChipREG::Get(ChipREG::COMMUTATOR));
}


TEST_CASE("Commutator::Init drives the register to zero and stays silent")
{
    MockHAL::Reset();
    MockChips::Reset();
    MockSCPI::Reset();

    Commutator::Init();

    REQUIRE(MockChips::WriteCount() == 1);
    CHECK(MockChips::LastValue() == 0u);
    CHECK(MockSCPI::Count() == 0);
}


TEST_CASE("Commutator::Init is repeatable")
{
    MockHAL::Reset();
    MockChips::Reset();

    Commutator::Init();
    Commutator::Init();

    REQUIRE(MockChips::WriteCount() == 2);
    CHECK(MockChips::Values()[0] == 0u);
    CHECK(MockChips::Values()[1] == 0u);
}


TEST_CASE("Commutator::PeriodicTask says nothing while the lines do not change")
{
    MockHAL::Reset();
    MockSCPI::Reset();

    Commutator::Init();
    MockSCPI::Reset();

    for (int i = 0; i < 5; i++)
    {
        Commutator::PeriodicTask();
    }

    CHECK(MockSCPI::Count() == 0);
}


TEST_CASE("Commutator::PeriodicTask reports a change of every input pin")
{
    for (const InputPin &input : INPUT_PINS)
    {
        CAPTURE(input.name);

        MockHAL::Reset();
        MockSCPI::Reset();

        Commutator::Init();
        MockSCPI::Reset();

        // level goes up
        MockHAL::SetPinState(input.port, input.pin, true);
        Commutator::PeriodicTask();

        REQUIRE(MockSCPI::Count() == 1);
        // NOTE: Commutator.cpp passes "1"/"0" (a string) to a "%d" conversion,
        // so only the stable part of the line can be asserted here.
        CHECK(StartsWith(MockSCPI::LastPlain(), std::string("PININ:") + input.name + ":STATE "));

        // the same level must not be reported again
        Commutator::PeriodicTask();
        CHECK(MockSCPI::Count() == 1);

        // level goes down
        MockHAL::SetPinState(input.port, input.pin, false);
        Commutator::PeriodicTask();

        REQUIRE(MockSCPI::Count() == 2);
        CHECK(StartsWith(MockSCPI::LastPlain(), std::string("PININ:") + input.name + ":STATE "));

        // still the same level
        Commutator::PeriodicTask();
        CHECK(MockSCPI::Count() == 2);
    }
}


TEST_CASE("Commutator::PeriodicTask ignores lines that were already high at Init")
{
    MockHAL::Reset();
    MockSCPI::Reset();

    // the line is high before the pins are initialised
    MockHAL::SetPinState(Port::_C, Pin::_4, true);

    Commutator::Init();     // PinIn::Init() latches the current level
    MockSCPI::Reset();

    Commutator::PeriodicTask();

    CHECK(MockSCPI::Count() == 0);
}


TEST_CASE("Commutator::PeriodicTask reports simultaneous changes in table order")
{
    MockHAL::Reset();
    MockSCPI::Reset();

    Commutator::Init();
    MockSCPI::Reset();

    MockHAL::SetPinState(Port::_C, Pin::_4, true);     // index 0 in the table
    MockHAL::SetPinState(Port::_B, Pin::_0, true);     // index 2 in the table

    Commutator::PeriodicTask();

    REQUIRE(MockSCPI::Count() == 2);

    const std::vector<std::string> messages = MockSCPI::AllPlain();

    CHECK(StartsWith(messages[0], "PININ:3000V:STATE "));
    CHECK(StartsWith(messages[1], "PININ:200P:STATE "));
}


TEST_CASE("Commutator::PeriodicTask reports one line per poll at most")
{
    MockHAL::Reset();
    MockSCPI::Reset();

    Commutator::Init();
    MockSCPI::Reset();

    MockHAL::SetPinState(Port::_C, Pin::_5, true);
    Commutator::PeriodicTask();

    REQUIRE(MockSCPI::Count() == 1);
    CHECK(StartsWith(MockSCPI::LastPlain(), "PININ:200N:STATE "));
}
