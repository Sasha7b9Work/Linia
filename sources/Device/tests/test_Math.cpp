#include "doctest.h"
#include "defines.h"
#include "Utils/Math.h"


//------------------------- Bit -------------------------

TEST_CASE("Bit::Get extracts a single bit")
{
    const uint8 value = 0xAC;   // 1010 1100

    CHECK(Bit::Get(value, 0) == false);
    CHECK(Bit::Get(value, 1) == false);
    CHECK(Bit::Get(value, 2) == true);
    CHECK(Bit::Get(value, 3) == true);
    CHECK(Bit::Get(value, 4) == false);
    CHECK(Bit::Get(value, 5) == true);
    CHECK(Bit::Get(value, 6) == false);
    CHECK(Bit::Get(value, 7) == true);
}


TEST_CASE("Bit::Get works for 16- and 32-bit values")
{
    CHECK(Bit::Get<uint16>(0x0001, 0) == true);
    CHECK(Bit::Get<uint16>(0x0001, 1) == false);
    CHECK(Bit::Get<uint16>(0x8000, 15) == true);
    CHECK(Bit::Get<uint16>(0x8000, 14) == false);

    CHECK(Bit::Get<uint>(0x80000000u, 31) == true);
    CHECK(Bit::Get<uint>(0x7FFFFFFFu, 31) == false);
    CHECK(Bit::Get<uint>(0x00000001u, 0) == true);
}


TEST_CASE("Bit::Set sets exactly one bit")
{
    uint8 value = 0;

    Bit::Set(value, 3);
    CHECK(value == 0x08);

    Bit::Set(value, 0);
    CHECK(value == 0x09);

    // repeated Set must not change anything
    Bit::Set(value, 3);
    CHECK(value == 0x09);

    CHECK(Bit::Get(value, 0) == true);
    CHECK(Bit::Get(value, 3) == true);
}


TEST_CASE("Bit::Set works for 16- and 32-bit values")
{
    uint16 half = 0;
    Bit::Set(half, 15);
    CHECK(half == 0x8000);

    uint word = 0;
    Bit::Set(word, 31);
    CHECK(word == 0x80000000u);
}


TEST_CASE("Bit::Clear clears exactly one bit")
{
    uint8 value = 0xFF;

    Bit::Clear(value, 0);
    CHECK(value == 0xFE);

    Bit::Clear(value, 7);
    CHECK(value == 0x7E);

    // clearing an already clear bit is a no-op
    Bit::Clear(value, 0);
    CHECK(value == 0x7E);
}


TEST_CASE("Bit::Clear works for 16- and 32-bit values")
{
    uint16 half = 0xFFFF;
    Bit::Clear(half, 15);
    CHECK(half == 0x7FFF);

    uint word = 0xFFFFFFFFu;
    Bit::Clear(word, 31);
    CHECK(word == 0x7FFFFFFFu);
}


TEST_CASE("Bit::Set and Bit::Clear do not touch neighbouring bits")
{
    uint16 value = 0;

    Bit::Set(value, 8);
    CHECK(value == 0x0100);

    Bit::Clear(value, 8);
    CHECK(value == 0x0000);

    uint16 all = 0xFFFF;
    Bit::Clear(all, 5);
    CHECK(all == 0xFFDF);
    CHECK(Bit::Get(all, 4) == true);
    CHECK(Bit::Get(all, 6) == true);
}


//------------------------- Math::Pow10 -------------------------

TEST_CASE("Math::Pow10 returns powers of ten")
{
    CHECK(Math::Pow10(0) == 1u);
    CHECK(Math::Pow10(1) == 10u);
    CHECK(Math::Pow10(2) == 100u);
    CHECK(Math::Pow10(3) == 1000u);
    CHECK(Math::Pow10(4) == 10000u);
    CHECK(Math::Pow10(5) == 100000u);
    CHECK(Math::Pow10(6) == 1000000u);
    CHECK(Math::Pow10(7) == 10000000u);
    CHECK(Math::Pow10(8) == 100000000u);
    CHECK(Math::Pow10(9) == 1000000000u);
}


TEST_CASE("Math::Pow10 overflows above 10^9 on a 32-bit uint")
{
    // Documents the current limit: 10^10 does not fit into 32 bits.
    // Unsigned overflow is well defined: 10^10 mod 2^32 == 1410065408.
    static_assert(sizeof(uint) == 4, "the test assumes a 32-bit uint");

    CHECK(Math::Pow10(10) == 1410065408u);
}


//------------------------- Math::Limitation -------------------------

TEST_CASE("Math::Limitation keeps a value inside the range")
{
    int value = 5;

    CHECK(Math::Limitation(&value, 0, 10) == 5);
    CHECK(value == 5);
}


TEST_CASE("Math::Limitation clamps a value below min")
{
    int value = -5;

    CHECK(Math::Limitation(&value, 0, 10) == 0);
    CHECK(value == 0);
}


TEST_CASE("Math::Limitation clamps a value above max")
{
    int value = 15;

    CHECK(Math::Limitation(&value, 0, 10) == 10);
    CHECK(value == 10);
}


TEST_CASE("Math::Limitation keeps the boundary values")
{
    int at_min = 0;
    int at_max = 10;

    CHECK(Math::Limitation(&at_min, 0, 10) == 0);
    CHECK(Math::Limitation(&at_max, 0, 10) == 10);

    // the call must be idempotent
    CHECK(Math::Limitation(&at_min, 0, 10) == 0);
    CHECK(at_min == 0);
    CHECK(at_max == 10);
}


TEST_CASE("Math::Limitation works with float")
{
    float value = 2.5f;

    CHECK(Math::Limitation(&value, -1.0f, 1.0f) == doctest::Approx(1.0f));
    CHECK(value == doctest::Approx(1.0f));

    value = -2.5f;
    CHECK(Math::Limitation(&value, -1.0f, 1.0f) == doctest::Approx(-1.0f));

    value = 0.5f;
    CHECK(Math::Limitation(&value, -1.0f, 1.0f) == doctest::Approx(0.5f));
}


TEST_CASE("Math::Limitation works with uint8")
{
    uint8 value = 200;

    CHECK(Math::Limitation(&value, static_cast<uint8>(0), static_cast<uint8>(100)) == 100);
    CHECK(value == 100);

    value = 50;
    CHECK(Math::Limitation(&value, static_cast<uint8>(0), static_cast<uint8>(100)) == 50);
}


TEST_CASE("Math::Limitation works with uint")
{
    uint value = 0;

    CHECK(Math::Limitation(&value, 1u, 4095u) == 1u);

    value = 5000;
    CHECK(Math::Limitation(&value, 1u, 4095u) == 4095u);
}


//------------------------- Math::Sign -------------------------

TEST_CASE("Math::Sign returns -1, 0 or 1")
{
    CHECK(Math::Sign(5) == 1);
    CHECK(Math::Sign(1) == 1);
    CHECK(Math::Sign(0) == 0);
    CHECK(Math::Sign(-1) == -1);
    CHECK(Math::Sign(-5) == -1);

    CHECK(Math::Sign(2.5f) == 1);
    CHECK(Math::Sign(0.0f) == 0);
    CHECK(Math::Sign(-2.5f) == -1);

    CHECK(Math::Sign(1e30) == 1);
    CHECK(Math::Sign(-1e30) == -1);
}
