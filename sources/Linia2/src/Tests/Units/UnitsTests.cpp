// 2026/12/10 17:05:03 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/Units/UnitsTests.h"
#include "Utils/StringUtils.h"
#include "Utils/String.h"
#include "Utils/Buffer.h"
#include "Utils/RingBuffer.h"
#include "Utils/Math.h"
#include "Utils/GlobalFunctions.h"
#include "IPPP/Real/RealDevice.h"
#include "IPPP/IDevice.h"
#include "Communicator/SPI/SPI.h"
#include "Settings/Tests/Library/Library.h"
#include "Settings/FileJSON.h"
#include "Settings/Color.h"
#pragma warning(push, 0)
    #include <wx/file.h>
#pragma warning(pop)
#if defined(_WIN32)
    #include <windows.h>
    #include <psapi.h>
    #pragma comment(lib, "psapi.lib")
#endif
#include <cstring>
#include <limits>
#include <string>
#include <vector>
#include <atomic>
#include <thread>


bool String2Int(char *, int *);


namespace
{
    bool UnitsTest_String2Int()
    {
        int value = 0;

        char overflow[] = "9999999999";

        if (String2Int(overflow, &value))
        {
            LOG_ERROR("String2Int приняла переполняющее число: %d", value);

            return false;
        }

        char empty[] = "";

        if (String2Int(empty, &value))
        {
            LOG_ERROR("String2Int приняла пустую строку");

            return false;
        }

        char normal[] = "123";
        char negative[] = "-5";
        char spaced[] = " 42";
        char garbage[] = "123abc";

        if (!String2Int(normal, &value) || (value != 123))
        {
            return false;
        }

        if (!String2Int(negative, &value) || (value != -5))
        {
            return false;
        }

        if (!String2Int(spaced, &value) || (value != 42))
        {
            return false;
        }

        if (String2Int(garbage, &value))
        {
            return false;
        }

        return true;
    }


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

        SU::GetWord("one two three", 1, word, sizeof(word));
        if (std::strcmp(word, "one") != 0)      return false;

        SU::GetWord("one two three", 3, word, sizeof(word));
        if (std::strcmp(word, "three") != 0)    return false;

        SU::GetWord("one two three", 4, word, sizeof(word));
        if (std::strcmp(word, "") != 0)         return false;

        SU::GetWord("  one   two ", 1, word, sizeof(word));
        if (std::strcmp(word, "one") != 0)      return false;

        SU::GetWord("  one   two ", 2, word, sizeof(word));
        if (std::strcmp(word, "two") != 0)      return false;

        if (SU::GetNumWords("a b c") != 3)      return false;
        if (SU::GetNumWords("  a   b  ") != 2)  return false;
        if (SU::GetNumWords("single") != 1)     return false;
        if (SU::GetNumWords("   ") != 0)        return false;

        return true;
    }


    bool UnitsTest_GetWordBounds()
    {
        struct Buffer
        {
            char out[32];
            char guard[128];
        };

        Buffer buffer = {};
        std::memset(buffer.guard, 0x5A, sizeof(buffer.guard));

        const char long_word[] = "0123456789012345678901234567890123456789";

        SU::GetWord(long_word, 1, buffer.out, sizeof(buffer.out));

        for (char c : buffer.guard)
        {
            if (c != (char)0x5A)
            {
                return false;
            }
        }

        if (std::strcmp(buffer.out, "0123456789012345678901234567890") != 0)
        {
            return false;
        }

        char word[32];

        SU::GetWord("one two", 0, word, sizeof(word));

        if (word[0] != '\0')
        {
            return false;
        }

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


    bool UnitsTest_RingBufferOverflow()
    {
        RingBuffer ring;

        for (int i = 0; i < 1024; i++)
        {
            ring.Push((char)(i & 0x7F));
        }

        if (ring.IsEmpty())
        {
            LOG_ERROR("Кольцевой буфер после 1024 байт считается пустым");

            return false;
        }

        if (ring.Push('Z'))
        {
            LOG_ERROR("Переполненный кольцевой буфер принял лишний байт");

            return false;
        }

        for (int i = 0; i < 1024; i++)
        {
            if (ring.Pop() != (char)(i & 0x7F))
            {
                LOG_ERROR("Переполнение кольцевого буфера затёрло непрочитанные данные");

                return false;
            }
        }

        return ring.IsEmpty();
    }


    bool UnitsTest_RingBufferThreadSafe()
    {
        RingBuffer ring;

        const int count = 100000;
        std::atomic<bool> start{ false };
        std::atomic<bool> failed{ false };

        std::thread producer([&]()
            {
                while (!start)
                {
                    std::this_thread::yield();
                }

                for (int i = 0; i < count && !failed; i++)
                {
                    const char value = (char)(i & 0x7F);
                    int attempts = 0;

                    while (!ring.Push(value))
                    {
                        if (++attempts > 100000)
                        {
                            failed = true;

                            break;
                        }

                        std::this_thread::yield();
                    }
                }
            });

        start = true;

        for (int i = 0; i < count && !failed; i++)
        {
            int attempts = 0;

            while (ring.IsEmpty())
            {
                if (++attempts > 100000)
                {
                    failed = true;

                    break;
                }

                std::this_thread::yield();
            }

            if (failed)
            {
                break;
            }

            if (ring.Pop() != (char)(i & 0x7F))
            {
                failed = true;

                break;
            }
        }

        producer.join();

        if (failed)
        {
            LOG_ERROR("RingBuffer: гонка доступа потеряла или исказила байты");

            return false;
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


    bool UnitsTest_Consist()
    {
        if (SU::Consist("Hello, world", "world") == nullptr)                    return false;
        if (std::strcmp(SU::Consist("Hello, world", "world"), "world") != 0)    return false;
        if (SU::Consist("abc", "abcd") != nullptr)                              return false;
        if (std::strcmp(SU::Consist("abc", "b"), "bc") != 0)                    return false;
        if (std::strcmp(SU::Consist("abc", ""), "abc") != 0)                    return false;

        return true;
    }


    bool UnitsTest_LeaveTheLastOnes()
    {
        if (SU::LeaveTheLastOnes("abcdef", 3) != wxT("def"))    return false;
        if (SU::LeaveTheLastOnes("abcdef", 6) != wxT("abcdef")) return false;
        if (SU::LeaveTheLastOnes("ab", 4) != wxT("  ab"))       return false;
        if (SU::LeaveTheLastOnes("abcd", 0) != wxT(""))         return false;

        return true;
    }


    bool UnitsTest_ReplaceVoltageUnitsToRU()
    {
        if (SU::ReplaceVoltageUnitsToRU(wxT("1 pV")) != wxT("1 пВ"))    return false;
        if (SU::ReplaceVoltageUnitsToRU(wxT("2 nV")) != wxT("2 нВ"))    return false;
        if (SU::ReplaceVoltageUnitsToRU(wxT("3 uV")) != wxT("3 мкВ"))   return false;
        if (SU::ReplaceVoltageUnitsToRU(wxT("4 mV")) != wxT("4 мВ"))    return false;
        if (SU::ReplaceVoltageUnitsToRU(wxT("5 kV")) != wxT("5 кВ"))    return false;
        if (SU::ReplaceVoltageUnitsToRU(wxT("6 V")) != wxT("6 В"))      return false;
        if (SU::ReplaceVoltageUnitsToRU(wxT("7 X")) != wxT("7 X"))      return false;

        return true;
    }


    bool UnitsTest_ReplaceCurrentUnitsToRU()
    {
        if (SU::ReplaceCurrentUnitsToRU(wxT("1 pA")) != wxT("1 пА"))    return false;
        if (SU::ReplaceCurrentUnitsToRU(wxT("2 nA")) != wxT("2 нА"))    return false;
        if (SU::ReplaceCurrentUnitsToRU(wxT("3 uA")) != wxT("3 мкА"))   return false;
        if (SU::ReplaceCurrentUnitsToRU(wxT("4 mA")) != wxT("4 мА"))    return false;
        if (SU::ReplaceCurrentUnitsToRU(wxT("5 A")) != wxT("5 А"))      return false;
        if (SU::ReplaceCurrentUnitsToRU(wxT("6 X")) != wxT("6 X"))      return false;

        return true;
    }


    bool UnitsTest_SplitToParameters()
    {
        Parameters parameters;

        SU::SplitToParameters("a=1\nb=2\njustword\nc=abc=def", parameters);

        if (parameters.parameters.size() != 3)                  return false;
        if (parameters.Find("a") != std::string("1"))           return false;
        if (parameters.Find("b") != std::string("2"))           return false;
        if (parameters.Find("c") != std::string("abc=def"))     return false;
        if (!parameters.Find("missing").empty())                return false;
        if (parameters.FindInt("a") != 1)                       return false;
        if (parameters.FindInt("missing") != -1)                return false;
        if (parameters.FindInt("c") != 0)                       return false;

        SU::SplitToParameters("x=10;y=20", parameters, ";");

        if (parameters.parameters.size() != 2)  return false;
        if (parameters.FindInt("x") != 10)      return false;
        if (parameters.FindInt("y") != 20)      return false;

        return true;
    }


    bool UnitsTest_WordsAccess()
    {
        Words words(wxT("one two three"));

        if (words.Size() != 3)                  return false;
        if (words.GetArrayElementCount() != 3)  return false;
        if (words.First() != wxT("one"))        return false;
        if (words.Last() != wxT("three"))       return false;
        if (!words.Consist(wxT("two")))         return false;
        if (words.Consist(wxT("four")))         return false;
        if (words.At(0) != std::string("one"))  return false;
        if (words[2] != wxT("three"))           return false;
        if (!words.At(3).empty())               return false;

        Words empty(wxT(""));

        if (empty.Size() != 0)                  return false;
        if (empty.GetArrayElementCount() != 0)  return false;
        if (!empty.First().empty())             return false;
        if (empty.Consist(wxT("one")))          return false;

        return true;
    }


    bool UnitsTest_StringEdit()
    {
        String text;

        if (text.Size() != 0)           return false;
        if (!(text == ""))              return false;

        text.Append("abc");

        if (!(text == "abc"))           return false;
        if (text.Size() != 3)           return false;

        text.Append("");
        text.Append("", 3);

        if (!(text == "abc"))           return false;

        text.Append(",def");
        text.Append("XYZ", 2);
        text.Append('!');

        if (!(text == "abc,defXY!"))    return false;

        text.RemoveFromEnd();

        if (!(text == "abc,defXY"))     return false;

        text.RemoveFromBegin(4);

        if (!(text == "defXY"))         return false;
        if (text.Size() != 5)           return false;

        text.RemoveFromBegin(text.Size());

        if (text.Size() != 0)           return false;
        if (!(text == ""))              return false;

        String original("hello");
        String copy(original);

        if (!(copy == "hello"))         return false;

        copy[0] = 'H';

        if (!(copy == "Hello"))         return false;
        if (!(original == "hello"))     return false;

        return true;
    }


    bool UnitsTest_StringNegativeIndex()
    {
        String text("abc");

        for (int i = -1; i >= -16; i--)
        {
            if (text[i] != '\0')
            {
                LOG_ERROR("String::operator[] при индексе %d вернул ненулевой символ", i);

                return false;
            }
        }

        if (text[0] != 'a')             return false;
        if (text[2] != 'c')             return false;
        if (text[3] != '\0')            return false;
        if (text[100] != '\0')          return false;

        return true;
    }


    bool UnitsTest_ColorPacking()
    {
        const Color color(0x12, 0x34, 0x56, 200);

        if (color.GetRed() != 0x12)             return false;
        if (color.GetGreen() != 0x34)           return false;
        if (color.GetBlue() != 0x56)            return false;
        if (color.GetBrightness() != 200)       return false;

        const Color opaque(0xAB, 0xCD, 0xEF);

        if (opaque.GetRed() != 0xAB)            return false;
        if (opaque.GetGreen() != 0xCD)          return false;
        if (opaque.GetBlue() != 0xEF)           return false;
        if (opaque.GetBrightness() != 255)      return false;

        return true;
    }


    class TestIDevice : public IDevice
    {
    public:

        ~TestIDevice() override
        {
            destroyed++;
        }

        bool Init() override { return true; }

        void DeInit() override { }

        void ApplicationTask() override { }

        bool IsConnected() const override { return false; }

        void SendCommand(pchar, ...) const override { }

        void SendBinaryData(void *, int) const override { }

        bool ReadData(int[NUMBER_ADC][POINTS_IN_SAMPLE_ADC], int[POINTS_IN_SAMPLE_ADC]) override { return false; }

        static int destroyed;
    };


    int TestIDevice::destroyed = 0;


    bool UnitsTest_IDeviceDestroy()
    {
        IDevice *saved = IDevice::impl;

        TestIDevice::destroyed = 0;

        IDevice::impl = new TestIDevice();

        IDevice::Destroy();

        const bool passed = (TestIDevice::destroyed == 1) && (IDevice::impl == nullptr);

        if (!passed)
        {
            LOG_ERROR("IDevice::Destroy не удалил устройство");
        }

        IDevice::impl = saved;

        return passed;
    }


    bool UnitsTest_StringWords()
    {
        String text("one two three");

        if (!(text.GetWord(1, " ") == "one"))       return false;
        if (!(text.GetWord(3, " ") == "three"))     return false;
        if (!(text.GetWord(4, " ") == ""))          return false;
        if (!(text.GetLastWord(" ") == "three"))    return false;
        if (!text.BeginWith("one"))                 return false;
        if (text.BeginWith("two"))                  return false;

        text.ToUpper();

        if (!(text == "ONE TWO THREE"))             return false;
        if (!text.BeginWith("ONE"))                 return false;
        if (text.BeginWith("one"))                  return false;
        if (!(text != "ONE"))                       return false;
        if (text[0] != 'O')                         return false;

        return true;
    }


    bool UnitsTest_MathIntersections()
    {
        std::vector<wxPoint> points = { wxPoint(0, 0), wxPoint(10, 10) };

        auto result = Math::GetIntersectionX(points, 5);

        if (!result.second)                     return false;
        if (result.first != wxPoint(5, 5))      return false;

        result = Math::GetIntersectionX(points, 0);

        if (!result.second)                     return false;
        if (result.first != wxPoint(0, 0))      return false;

        result = Math::GetIntersectionX(points, 15);

        if (result.second)                      return false;
        if (result.first != wxPoint(15, 10))    return false;

        std::vector<wxPoint> vertical = { wxPoint(5, 0), wxPoint(5, 10) };

        result = Math::GetIntersectionX(vertical, 5);

        if (!result.second)                     return false;
        if (result.first != wxPoint(5, 0))      return false;

        result = Math::GetIntersectionY(points, 5);

        if (!result.second)                     return false;
        if (result.first != wxPoint(5, 5))      return false;

        result = Math::GetIntersectionY(points, 15);

        if (result.second)                      return false;
        if (result.first != wxPoint(0, 15))     return false;

        std::vector<wxPoint> empty;

        result = Math::GetIntersectionX(empty, 3);

        if (result.second)                      return false;
        if (result.first != wxPoint(0, 3))      return false;

        result = Math::GetIntersectionY(empty, 4);

        if (result.second)                      return false;
        if (result.first != wxPoint(0, 4))      return false;

        return true;
    }


    bool UnitsTest_CalculateCRC32()
    {
        const char check[] = "123456789";

        if (GF::CalculateCRC32(check, (int)std::strlen(check)) != 0x2DFD2D88u)     return false;
        if (GF::CalculateCRC32("", 0) != 0u)                                        return false;

        const char hello[] = "Hello, world";

        if (GF::CalculateCRC32(hello, (int)std::strlen(hello)) != 0x9C4F6FADu)     return false;

        const char abc[] = "ABC";

        if (GF::CalculateCRC32(abc, (int)std::strlen(abc)) != 0x5CC2DA5Au)         return false;

        return true;
    }


    bool UnitsTest_SPIReadFrame()
    {
        if (SPI::IsReady())
        {
            return true;
        }

        uint16 data[5] = { 0xAAAA, 0xBBBB, 0xCCCC, 0xDDDD, 0xEEEE };

        if (RealDevice::ReadFrame(data))
        {
            LOG_ERROR("ReadFrame вернул успех при недоступном SPI");

            return false;
        }

        for (int i = 0; i < 5; i++)
        {
            if (data[i] != (uint16)(0xAAAA + i * 0x1111))
            {
                LOG_ERROR("ReadFrame изменил буфер при ошибке SPI");

                return false;
            }
        }

        return true;
    }


    bool UnitsTest_LibraryNoLeaksOnRem()
    {
#if defined(_WIN32)
        const int count = 20000;

        wxString content = wxT("{");

        for (int i = 0; i < count; i++)
        {
            if (i)
            {
                content += wxT(",");
            }

            content += wxString::Format(wxT("\"REM%d\":{\"name\":\"x\"}"), i);
        }

        content += wxT("}");

        const wxString name = wxT("linia_library_leak_test.json");
        const wxString path = wxString::FromUTF8(GF::GetFullPath(name.ToUTF8().data()).c_str());

        if (wxFileExists(path))
        {
            wxRemoveFile(path);
        }

        const std::string utf(content.ToUTF8().data());
        {
            wxFile file;

            const int len = (int)utf.size();
            const int written = file.Create(path) ? (int)file.Write(utf.data(), (size_t)len) : -1;

            if (written != len)
            {
                file.Close();
                wxRemoveFile(path);

                return false;
            }
        }

        FileJSON json;

        if (!json.Load(name.ToUTF8().data()))
        {
            wxRemoveFile(path);

            return false;
        }

        Library library;

        PROCESS_MEMORY_COUNTERS_EX before = {};
        PROCESS_MEMORY_COUNTERS_EX after = {};

        GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&before, sizeof(before));
        const bool ok = library.Read(&json);
        GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&after, sizeof(after));

        wxRemoveFile(path);

        if (!ok)
        {
            return false;
        }

        const long long leaked = (long long)after.PrivateUsage - (long long)before.PrivateUsage;

        if (leaked > 500 * 1024)
        {
            LOG_ERROR("Library::Read: утечка при REM-блоках: %lld байт", leaked);

            return false;
        }

        return true;
#else
        return true;
#endif
    }


    bool UnitsTest_BitSet128FromASCII()
    {
        const wxString text = wxT("0123456789ABCDEFFEDCBA9876543210");

        BitSet128 value;
        value.FromASCII(text);

        if (value.word64[1] != 0x0123456789ABCDEFull)
        {
            LOG_ERROR("BitSet128::FromASCII потеряла старшую половину: %016llX", value.word64[1]);

            return false;
        }

        if (value.word64[0] != 0xFEDCBA9876543210ull)
        {
            LOG_ERROR("BitSet128::FromASCII неверно разобрала младшую половину: %016llX", value.word64[0]);

            return false;
        }

        if (value.ToASCII() != text)
        {
            return false;
        }

        const wxString long_input = wxT("FFFFFFFF0123456789ABCDEFFEDCBA9876543210");

        BitSet128 limited;
        limited.FromASCII(long_input);

        if (limited.ToASCII() != text)
        {
            LOG_ERROR("BitSet128::FromASCII не ограничивает длину входа: %s",
                limited.ToASCII().ToUTF8().data());

            return false;
        }

        BitSet128 short_value;
        short_value.FromASCII(wxT("ABC"));

        if ((short_value.word64[1] != 0) || (short_value.word64[0] != 0xABC))
        {
            return false;
        }

        return true;
    }
}


const Tests::TestGroup &UnitsTests::Group()
{
    static const Tests::TestGroup group
    {
        wxT("Юнит-тесты"),
        {
            { wxT("BeginWith"),                       UnitsTest_BeginWith,
                wxT("Проверка префикса строки, включая пустые строки") },
            { wxT("String2Int"),                      UnitsTest_String2Int,
                wxT("Разбор int: переполнение, пустая строка, знак, пробелы и мусор") },
            { wxT("UIntFromString"),                  UnitsTest_UIntFromString,
                wxT("Преобразование строки в uint: пробелы, мусор после числа, максимум") },
            { wxT("UInt64FromString"),                UnitsTest_UInt64FromString,
                wxT("Преобразование строки в uint64, включая максимальное значение") },
            { wxT("UInt64FromHex"),                   UnitsTest_UInt64FromHex,
                wxT("Преобразование шестнадцатеричной строки в uint64 в обоих регистрах") },
            { wxT("GetWord/GetNumWords"),             UnitsTest_GetWordAndNumWords,
                wxT("Получение слова по номеру и подсчёт количества слов") },
            { wxT("GetWord: границы"),                UnitsTest_GetWordBounds,
                wxT("GetWord ограничивает длину слова буфером и не читает слово с номером 0") },
            { wxT("BinToString"),                     UnitsTest_BinToString,
                wxT("Двоичное представление числа с заданной шириной") },
            { wxT("StringToDouble"),                  UnitsTest_StringToDouble,
                wxT("Разбор значения с единицами измерения: нА, кВ, мВ, мкА и т.п.") },
            { wxT("SplitToWords (>1024)"),            UnitsTest_SplitToWordsLongLine,
                wxT("Разбор строки длиннее 1024 символов и строки с повторными пробелами") },
            { wxT("Buffer/RingBuffer"),               UnitsTest_BufferAndRingBuffer,
                wxT("Буфер фиксированного размера и кольцевой буфер: добавление, поиск, переполнение") },
            { wxT("RingBuffer: переполнение"),        UnitsTest_RingBufferOverflow,
                wxT("Заполненный RingBuffer не считается пустым и не затирает непрочитанные данные") },
            { wxT("RingBuffer: потокобезопасность"),  UnitsTest_RingBufferThreadSafe,
                wxT("Одновременные Push и Pop из разных потоков не теряют и не искажают байты") },
            { wxT("Math::InRange/GF::ApproxEqual"),   UnitsTest_MathAndApproxEqual,
                wxT("Проверка попадания в диапазон и сравнение чисел с допуском") },
            { wxT("Consist"),                         UnitsTest_Consist,
                wxT("Поиск подстроки в строке с возвратом оставшейся части") },
            { wxT("LeaveTheLastOnes"),                UnitsTest_LeaveTheLastOnes,
                wxT("Выделение последних N символов с дополнением пробелами") },
            { wxT("ReplaceVoltageUnitsToRU"),         UnitsTest_ReplaceVoltageUnitsToRU,
                wxT("Замена единиц напряжения на русские обозначения: пВ, нВ, мкВ, кВ и т.д.") },
            { wxT("ReplaceCurrentUnitsToRU"),         UnitsTest_ReplaceCurrentUnitsToRU,
                wxT("Замена единиц тока на русские обозначения: пА, нА, мкА, мА и т.д.") },
            { wxT("SplitToParameters"),               UnitsTest_SplitToParameters,
                wxT("Разбор параметров вида ключ=значение с разными разделителями") },
            { wxT("Words::First/Last/Consist"),       UnitsTest_WordsAccess,
                wxT("Доступ к словам: первое, последнее, поиск, пустая строка") },
            { wxT("String: правка"),                  UnitsTest_StringEdit,
                wxT("Добавление и удаление символов в String, копирование строк") },
            { wxT("String: отрицательный индекс"),    UnitsTest_StringNegativeIndex,
                wxT("operator[] при отрицательном индексе возвращает нулевой символ") },
            { wxT("Color: упаковка"),                 UnitsTest_ColorPacking,
                wxT("Упаковка и распаковка каналов цвета и яркости") },
            { wxT("String: слова/регистр"),           UnitsTest_StringWords,
                wxT("Получение слов, смена регистра и сравнение строк String") },
            { wxT("Math::GetIntersectionX/Y"),        UnitsTest_MathIntersections,
                wxT("Пересечение ломаной с вертикальной и горизонтальной линией") },
            { wxT("GF::CalculateCRC32"),              UnitsTest_CalculateCRC32,
                wxT("Расчёт CRC32 для известных строк и пустых данных") },
            { wxT("BitSet128::FromASCII"),            UnitsTest_BitSet128FromASCII,
                wxT("Разбор 128-битного hex: обе половины, ограничение длины и короткая строка") },
            { wxT("SPI: отказ ReadFPGA"),             UnitsTest_SPIReadFrame,
                wxT("При отказе SPI кадр не считается прочитанным и буфер не меняется") },
            { wxT("Библиотека: без утечек"),          UnitsTest_LibraryNoLeaksOnRem,
                wxT("Загрузка библиотеки с REM-блоками не оставляет утечек памяти") },
            { wxT("IDevice: удаление"),               UnitsTest_IDeviceDestroy,
                wxT("IDevice::Destroy удаляет устройство и обнуляет указатель") },
        }
    };

    return group;
}

