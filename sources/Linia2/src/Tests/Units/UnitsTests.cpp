// 2026/12/10 17:05:03 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/Units/UnitsTests.h"
#include "Utils/StringUtils.h"
#include "Utils/Buffer.h"
#include "Utils/RingBuffer.h"
#include "Utils/Math.h"
#include "Utils/GlobalFunctions.h"
#include <cstring>
#include <limits>


namespace
{
    bool UnitsTest_BeginWith()
    {
        if (!SU::BeginWith("Hello, world", "Hello"))    return false;
        if (!SU::BeginWith("Hello", "Hello"))           return false;
        if (!SU::BeginWith("Hello", ""))                return false;
        if (SU::BeginWith("Hell", "Hello"))             return false;
        if (SU::BeginWith("", "H"))                     return false;

        return true;
    }


    bool UnitsTest_UIntFromString()
    {
        if (SU::UIntFromString("12345") != 12345u)              return false;
        if (SU::UIntFromString("0") != 0u)                      return false;
        if (SU::UIntFromString(" 42") != 42u)                   return false;
        if (SU::UIntFromString("123abc") != 123u)               return false;
        if (SU::UIntFromString("") != 0u)                       return false;
        if (SU::UIntFromString("4294967295") != 4294967295u)    return false;

        return true;
    }


    bool UnitsTest_UInt64FromString()
    {
        if (SU::UInt64FromString("42") != 42ull)                return false;
        if (SU::UInt64FromString(" 42 ") != 42ull)              return false;
        if (SU::UInt64FromString("42abc") != 42ull)             return false;
        if (SU::UInt64FromString("") != 0ull)                   return false;
        if (SU::UInt64FromString("18446744073709551615") != std::numeric_limits<uint64>::max()) return false;

        return true;
    }


    bool UnitsTest_UInt64FromHex()
    {
        if (SU::UInt64FromHex("0") != 0ull)                     return false;
        if (SU::UInt64FromHex("FF") != 255ull)                  return false;
        if (SU::UInt64FromHex("ff") != 255ull)                  return false;
        if (SU::UInt64FromHex("100") != 256ull)                 return false;
        if (SU::UInt64FromHex("DEADBEEF") != 0xDEADBEEFull)     return false;
        if (SU::UInt64FromHex("FFFFFFFFFFFFFFFF") != std::numeric_limits<uint64>::max()) return false;

        return true;
    }


    bool UnitsTest_GetWordAndNumWords()
    {
        char word[32];

        SU::GetWord("one two three", 1, word);
        if (std::strcmp(word, "one") != 0)      return false;

        SU::GetWord("one two three", 3, word);
        if (std::strcmp(word, "three") != 0)    return false;

        SU::GetWord("one two three", 4, word);
        if (std::strcmp(word, "") != 0)         return false;

        SU::GetWord("  one   two ", 1, word);
        if (std::strcmp(word, "one") != 0)      return false;

        SU::GetWord("  one   two ", 2, word);
        if (std::strcmp(word, "two") != 0)      return false;

        if (SU::GetNumWords("a b c") != 3)      return false;
        if (SU::GetNumWords("  a   b  ") != 2)  return false;
        if (SU::GetNumWords("single") != 1)     return false;
        if (SU::GetNumWords("   ") != 0)        return false;

        return true;
    }


    bool UnitsTest_BinToString()
    {
        if (SU::BinToString(0x0, 4) != "0000")                  return false;
        if (SU::BinToString(0xA, 4) != "1010")                  return false;
        if (SU::BinToString(0x1, 8) != "00000001")              return false;
        if (SU::BinToString(0xFF, 8) != "11111111")             return false;
        if (SU::BinToString(0xABCD, 16) != "1010101111001101")  return false;
        if (SU::BinToString(0x0, 0) != "")                      return false;

        return true;
    }


    bool UnitsTest_StringToDouble()
    {
        if (!GF::ApproxEqual(SU::StringToDouble("20 nA"), 20e-9))   return false;
        if (!GF::ApproxEqual(SU::StringToDouble("2 kV"), 2000.0))   return false;
        if (!GF::ApproxEqual(SU::StringToDouble("150 mV"), 0.15))   return false;
        if (!GF::ApproxEqual(SU::StringToDouble("3 uA"), 3e-6))     return false;
        if (!GF::ApproxEqual(SU::StringToDouble("1 pA"), 1e-12))    return false;
        if (!GF::ApproxEqual(SU::StringToDouble("-5 V"), -5.0))     return false;
        if (!GF::ApproxEqual(SU::StringToDouble("5 V"), 5.0))       return false;

        return true;
    }


    bool UnitsTest_SplitToWordsLongLine()
    {
        wxString line;

        for (int i = 0; i < 400; i++)
        {
            if (i)
            {
                line += ' ';
            }

            line += wxString::Format("word%d", i);
        }

        if (line.Length() <= 1024)
        {
            return false;
        }

        Words words(line);

        SU::SplitToWords(line, words);

        if (words.Size() != 400)        return false;
        if (words.At(0) != "word0")     return false;
        if (words.At(399) != "word399") return false;

        SU::SplitToWords("one   two", words);

        if (words.Size() != 2)      return false;
        if (words.At(0) != "one")   return false;
        if (words.At(1) != "two")   return false;

        return true;
    }


    bool UnitsTest_BufferAndRingBuffer()
    {
        Buffer<8> buffer;

        if (buffer.Size() != 0)     return false;

        for (int i = 0; i < 8; i++)
        {
            if (!buffer.Append((uint8)i))   return false;
        }

        if (buffer.Append((uint8)8))    return false;
        if (buffer.Size() != 8)         return false;
        if (buffer[8] != 0)             return false;

        buffer.Clear();

        if (buffer.Size() != 0)     return false;

        const char abc[] = { 'a', 'b', 'c' };

        if (!buffer.Append(abc, 3))                 return false;
        if (buffer.Position("bc", 2) != 1)          return false;
        if (buffer.Position("abcd", 4) != -1)       return false;
        if (buffer.Append(abc, 7))                  return false;
        if (buffer.Size() != 3)                     return false;

        buffer.RemoveFirst(1);

        if (buffer.Size() != 2)                             return false;
        if (buffer.Data()[0] != 'b')                        return false;
        if (buffer.Data()[1] != 'c')                        return false;

        buffer.RemoveFirst(10);

        if (buffer.Size() != 0)     return false;

        RingBuffer ring;

        if (!ring.IsEmpty())    return false;

        ring.Push('a');
        ring.Push('b');
        ring.Push('c');

        if (ring.Pop() != 'a')  return false;
        if (ring.Pop() != 'b')  return false;
        if (ring.Pop() != 'c')  return false;

        if (!ring.IsEmpty())    return false;

        for (int i = 0; i < 1024; i++)
        {
            ring.Push((char)(i % 128));
        }

        for (int i = 0; i < 1024; i++)
        {
            if (ring.Pop() != (char)(i % 128))  return false;
        }

        return ring.IsEmpty();
    }


    bool UnitsTest_MathAndApproxEqual()
    {
        if (!Math::InRange(0, 0, 10))           return false;
        if (!Math::InRange(10, 0, 10))          return false;
        if (Math::InRange(-1, 0, 10))           return false;
        if (Math::InRange(11, 0, 10))           return false;
        if (!Math::InRange(0.5, 0.0, 1.0))      return false;

        if (!GF::ApproxEqual(1.0, 1.0))         return false;
        if (!GF::ApproxEqual(1.0, 1.00001))     return false;
        if (GF::ApproxEqual(1.0, 1.00003))      return false;
        if (GF::ApproxEqual(1.0, -1.0))         return false;
        if (!GF::ApproxEqual(0.0, 0.0))         return false;

        return true;
    }
}


const Tests::TestGroup &UnitsTests::Group()
{
    static const Tests::TestGroup group
    {
        wxT("Юнит-тесты"),
        {
            { wxT("BeginWith"),                       UnitsTest_BeginWith },
            { wxT("UIntFromString"),                  UnitsTest_UIntFromString },
            { wxT("UInt64FromString"),                UnitsTest_UInt64FromString },
            { wxT("UInt64FromHex"),                   UnitsTest_UInt64FromHex },
            { wxT("GetWord/GetNumWords"),             UnitsTest_GetWordAndNumWords },
            { wxT("BinToString"),                     UnitsTest_BinToString },
            { wxT("StringToDouble"),                  UnitsTest_StringToDouble },
            { wxT("SplitToWords (>1024)"),            UnitsTest_SplitToWordsLongLine },
            { wxT("Buffer/RingBuffer"),               UnitsTest_BufferAndRingBuffer },
            { wxT("Math::InRange/GF::ApproxEqual"),   UnitsTest_MathAndApproxEqual },
        }
    };

    return group;
}

