#include "doctest.h"
#include "defines.h"
#include "Utils/Log.h"
#include "mocks.h"

#include <cstdlib>
#include <string>
#include <vector>


namespace
{
    struct ParsedRecord
    {
        bool        ok = false;
        int         counter = 0;
        std::string tail;       // everything after the "%4d" counter field
    };


    // Splits ":LOG:Log   7 : file: 12 : - message" into the counter and the rest.
    ParsedRecord Parse(const std::string &line, const std::string &prefix)
    {
        ParsedRecord result;

        if (line.size() < prefix.size() + 4)
        {
            return result;
        }

        if (line.compare(0, prefix.size(), prefix) != 0)
        {
            return result;
        }

        const std::string counter_field = line.substr(prefix.size(), 4);

        for (size_t i = 0; i < counter_field.size(); i++)
        {
            const char symbol = counter_field[i];

            if (symbol != ' ' && (symbol < '0' || symbol > '9'))
            {
                return result;
            }
        }

        result.ok      = true;
        result.counter = std::atoi(counter_field.c_str());
        result.tail    = line.substr(prefix.size() + 4);

        return result;
    }


    // The same right alignment that SU::LeaveTheLastOnes() performs.
    std::string Pad(const std::string &text, int width)
    {
        if (static_cast<int>(text.size()) >= width)
        {
            return text.substr(text.size() - static_cast<size_t>(width));
        }

        return std::string(static_cast<size_t>(width - static_cast<int>(text.size())), ' ') + text;
    }
}


TEST_CASE("Log::Write builds the documented SCPI line")
{
    MockSCPI::Reset();

    const std::string file = "C:/work/project/src/Utils/SomeSourceFile.cpp";

    Log::Write(file.c_str(), 42, "value=%d", 7);

    REQUIRE(MockSCPI::Count() == 1);

    const ParsedRecord record = Parse(MockSCPI::LastPlain(), ":LOG:Log");

    REQUIRE(record.ok);
    CHECK(record.tail == " : " + Pad(file, 27) + ":" + " 42" + " : - " + "value=7");
}


TEST_CASE("Log::Warning uses the WARN prefix and a 26-character file field")
{
    MockSCPI::Reset();

    const std::string file = "C:/work/project/src/Device/SomeDeviceFile.cpp";

    Log::Warning(file.c_str(), 7, "low voltage %d mV", 4200);

    REQUIRE(MockSCPI::Count() == 1);

    const ParsedRecord record = Parse(MockSCPI::LastPlain(), ":LOG:WARN");

    REQUIRE(record.ok);
    CHECK(record.tail == " : " + Pad(file, 26) + ":" + "  7" + " : - " + "low voltage 4200 mV");
}


TEST_CASE("Log::Error uses the ERROR prefix and a 19-character file field")
{
    MockSCPI::Reset();

    const std::string file = "C:/work/project/src/Device/SomeDeviceFile.cpp";

    Log::Error(file.c_str(), 128, "adc timeout");

    REQUIRE(MockSCPI::Count() == 1);

    const ParsedRecord record = Parse(MockSCPI::LastPlain(), ":LOG:!!!ERROR!!!");

    REQUIRE(record.ok);
    CHECK(record.tail == " : " + Pad(file, 19) + ":" + "128" + " : - " + "adc timeout");
}


TEST_CASE("Log: the record counter grows by one for every message")
{
    MockSCPI::Reset();

    Log::Write("file.cpp", 1, "first");
    Log::Write("file.cpp", 2, "second");
    Log::Warning("file.cpp", 3, "third");
    Log::Error("file.cpp", 4, "fourth");

    REQUIRE(MockSCPI::Count() == 4);

    const std::vector<std::string> lines = MockSCPI::AllPlain();

    const ParsedRecord first  = Parse(lines[0], ":LOG:Log");
    const ParsedRecord second = Parse(lines[1], ":LOG:Log");
    const ParsedRecord third  = Parse(lines[2], ":LOG:WARN");
    const ParsedRecord fourth = Parse(lines[3], ":LOG:!!!ERROR!!!");

    REQUIRE(first.ok);
    REQUIRE(second.ok);
    REQUIRE(third.ok);
    REQUIRE(fourth.ok);

    CHECK(second.counter == first.counter + 1);
    CHECK(third.counter == second.counter + 1);
    CHECK(fourth.counter == third.counter + 1);
}


TEST_CASE("Log: a short file name is padded up to the field width")
{
    MockSCPI::Reset();

    Log::Write("abc.cpp", 1, "x");

    REQUIRE(MockSCPI::Count() == 1);

    const ParsedRecord record = Parse(MockSCPI::LastPlain(), ":LOG:Log");

    REQUIRE(record.ok);
    CHECK(record.tail == " : " + std::string(20, ' ') + "abc.cpp" + ":" + "  1" + " : - " + "x");
}


TEST_CASE("Log: every transmitted character has bit 7 set")
{
    MockSCPI::Reset();

    Log::Write("file.cpp", 1, "ABC xyz 0123");

    const std::string raw = MockSCPI::LastRaw();

    REQUIRE(raw.empty() == false);

    for (size_t i = 0; i < raw.size(); i++)
    {
        CHECK((static_cast<uint8>(raw[i]) & 0x80) == 0x80);
    }

    // after clearing bit 7 the payload must be plain printable ASCII
    const std::string plain = MockSCPI::LastPlain();

    for (size_t i = 0; i < plain.size(); i++)
    {
        CHECK(plain[i] >= 0x20);
        CHECK(plain[i] <  0x7F);
    }
}


TEST_CASE("Log: a message without arguments is transmitted as is")
{
    MockSCPI::Reset();

    Log::Write("file.cpp", 3, "plain message");

    REQUIRE(MockSCPI::Count() == 1);
    CHECK(MockSCPI::LastPlain().find(" : - plain message") != std::string::npos);
}
