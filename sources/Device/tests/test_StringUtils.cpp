#include "doctest.h"
#include "defines.h"
#include "Utils/StringUtils.h"

#include <cstring>
#include <string>


//------------------------- SU::BeginWith -------------------------

TEST_CASE("SU::BeginWith detects a prefix")
{
    CHECK(SU::BeginWith("hello", "hello") == true);
    CHECK(SU::BeginWith("hello", "hell") == true);
    CHECK(SU::BeginWith("hello", "he") == true);
    CHECK(SU::BeginWith("hello", "h") == true);
}


TEST_CASE("SU::BeginWith rejects a non-prefix")
{
    CHECK(SU::BeginWith("hello", "world") == false);
    CHECK(SU::BeginWith("hello", "hellx") == false);
    // the same characters, but not at the beginning
    CHECK(SU::BeginWith("hello", "ello") == false);
    // comparison is case sensitive
    CHECK(SU::BeginWith("Hello", "hello") == false);
    CHECK(SU::BeginWith("hello", "Hello") == false);
}


TEST_CASE("SU::BeginWith handles a prefix longer than the string")
{
    CHECK(SU::BeginWith("hi", "hello") == false);
    CHECK(SU::BeginWith("", "a") == false);
}


TEST_CASE("SU::BeginWith treats an empty prefix as a match")
{
    // strlen("") == 0, so memcmp compares zero bytes and always succeeds
    CHECK(SU::BeginWith("hello", "") == true);
    CHECK(SU::BeginWith("", "") == true);
}


//------------------------- SU::LeaveTheLastOnes -------------------------

TEST_CASE("SU::LeaveTheLastOnes returns the tail of a long string")
{
    CHECK(std::string(SU::LeaveTheLastOnes("hello", 5)) == "hello");
    CHECK(std::string(SU::LeaveTheLastOnes("hello", 3)) == "llo");
    CHECK(std::string(SU::LeaveTheLastOnes("hello", 1)) == "o");
    CHECK(std::string(SU::LeaveTheLastOnes("hello", 0)) == "");
}


TEST_CASE("SU::LeaveTheLastOnes pads a short string with leading spaces")
{
    // the result points to an internal static buffer: copy it immediately
    CHECK(std::string(SU::LeaveTheLastOnes("hi", 5)) == "   hi");
    CHECK(std::string(SU::LeaveTheLastOnes("abc", 4)) == " abc");
    CHECK(std::string(SU::LeaveTheLastOnes("", 3)) == "   ");
}


TEST_CASE("SU::LeaveTheLastOnes: width equal to the length returns the string itself")
{
    CHECK(std::string(SU::LeaveTheLastOnes("abc", 3)) == "abc");
}


TEST_CASE("SU::LeaveTheLastOnes is used for right-aligned columns")
{
    const char *file = "C:/work/project/src/Utils/StringUtils.cpp";

    CHECK(std::string(SU::LeaveTheLastOnes(file, 27)) == "t/src/Utils/StringUtils.cpp");
}


//------------------------- SU::CharIs -------------------------

TEST_CASE("SU::CharIs checks membership in a mask")
{
    CHECK(SU::CharIs('5', "0123456789") == true);
    CHECK(SU::CharIs('0', "0123456789") == true);
    CHECK(SU::CharIs('9', "0123456789") == true);
    CHECK(SU::CharIs('a', "0123456789") == false);
    CHECK(SU::CharIs(' ', "0123456789") == false);

    CHECK(SU::CharIs('a', "abc") == true);
    CHECK(SU::CharIs('c', "abc") == true);
    CHECK(SU::CharIs('z', "abc") == false);
}


TEST_CASE("SU::CharIs accepts the terminating zero unconditionally")
{
    CHECK(SU::CharIs('\0', "") == true);
    CHECK(SU::CharIs('\0', "abc") == true);
}


TEST_CASE("SU::CharIs with an empty mask accepts nothing")
{
    CHECK(SU::CharIs('a', "") == false);
}


TEST_CASE("SU::CharIs works for numeric masks used by the parser")
{
    CHECK(SU::CharIs('-', "-+0123456789") == true);
    CHECK(SU::CharIs('+', "-+0123456789") == true);
    CHECK(SU::CharIs('.', "-+0123456789") == false);
    CHECK(SU::CharIs(',', "-+0123456789") == false);
}
