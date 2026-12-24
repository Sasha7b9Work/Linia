// 2025/10/23 12:29:08 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "IPPP/SCPI/SCPI.h"
#include "Utils/StringUtils.h"
#include "IPPP/Real/PinsDevice.h"
#include "GUI/PageDebug/Notebook/PageSTM32.h"
#include "GUI/PageDebug/PageDebug.h"
#include <cerrno>
#include <cstdlib>
#include <limits>


namespace
{
    bool ParseNumber(pchar &cursor, int base, unsigned long &value)
    {
        char *end = nullptr;

        errno = 0;

        const unsigned long result = std::strtoul(cursor, &end, base);

        if ((end == cursor) || (errno == ERANGE))
        {
            return false;
        }

        cursor = end;
        value = result;

        return true;
    }


    bool ParseSeparatedNumber(pchar &cursor, int base, unsigned long &value)
    {
        if (*cursor != ' ')
        {
            return false;
        }

        cursor++;

        return ParseNumber(cursor, base, value);
    }


    bool AtEnd(pchar cursor)
    {
        while (*cursor == ' ')
        {
            cursor++;
        }

        return *cursor == '\0';
    }
}


namespace SCPI
{
    static bool FuncPinIn(pchar);
    static bool FuncLog(pchar);
    static bool FuncPing(pchar);
    static bool FuncUpgrade(pchar);
    static bool FuncInfo(pchar);

    StructSCPI head[] =
    {
        { "PININ",    FuncPinIn,   nullptr },
        { "LOG",      FuncLog,     nullptr },
        { "PING",     FuncPing,    nullptr },
        { "UPGRADE",  FuncUpgrade, nullptr },
        { "INFO",     FuncInfo,    nullptr },
        { nullptr,    nullptr,     nullptr }
    };
}


bool SCPI::FuncPinIn(pchar command)
{
    Words words{ command };

    SU::SplitToWords(command, words, " :");

    if (words.Size() == 3 && words[1] == "STATE")
    {
        for (int i = 0; i < PinDevice::Count; i++)
        {
            PinInDevice *pin = pinsD[i];

            if (pin->Name() == words[0])
            {
                uint value = SU::UIntFromString(words[2].c_str());

                pin->SetState(value != 0);

                return true;
            }
        }

        return false;
    }

    return false;
}


bool SCPI::FuncLog(pchar command)
{
    Log::LogMCU(command);

    return true;
}


bool SCPI::FuncPing(pchar)
{
    LOG_WRITE("Пинг");

    return true;
}


#define SU_BEGIN_WITH(string)               \
    if(SU::BeginWith(command, string))      \
    {                                       \
        command += std::strlen(string);     \
        char *pos = nullptr;                \
        (void)pos;


bool SCPI::FuncUpgrade(pchar command)
{
    SU_BEGIN_WITH("START")
        PageSTM32::self->OnConfirmUpgradeStart();
    return true;
}
    else SU_BEGIN_WITH("HEAD ")
        unsigned long num_block = 0;
        unsigned long size = 0;
        unsigned long crc32 = 0;

        if (!ParseNumber(command, 10, num_block) ||
            !ParseSeparatedNumber(command, 10, size) ||
            !ParseSeparatedNumber(command, 16, crc32) ||
            !AtEnd(command) ||
            (num_block > (unsigned long)std::numeric_limits<int>::max()) ||
            (size > (unsigned long)std::numeric_limits<int>::max()) ||
            (crc32 > (unsigned long)std::numeric_limits<uint>::max()))
        {
            return false;
        }

        PageSTM32::self->OnConfirmHeadBlock((int)num_block, (int)size, (uint)crc32);
        return true;
    }
    else SU_BEGIN_WITH("CONTENT ")
        unsigned long num_block = 0;
        unsigned long size = 0;
        unsigned long crc32 = 0;

        if (!ParseNumber(command, 10, num_block) ||
            !ParseSeparatedNumber(command, 10, size) ||
            !ParseSeparatedNumber(command, 16, crc32) ||
            !AtEnd(command) ||
            (num_block > (unsigned long)std::numeric_limits<int>::max()) ||
            (size > (unsigned long)std::numeric_limits<int>::max()) ||
            (crc32 > (unsigned long)std::numeric_limits<uint>::max()))
        {
            return false;
        }

        PageSTM32::self->OnConfirmContentBlock((int)num_block, (int)size, (uint)crc32);
        return true;
    }
    else SU_BEGIN_WITH("END ")
        unsigned long size = 0;
        unsigned long crc32 = 0;

        if (!ParseNumber(command, 10, size) ||
            !ParseSeparatedNumber(command, 16, crc32) ||
            !AtEnd(command) ||
            (size > (unsigned long)std::numeric_limits<int>::max()) ||
            (crc32 > (unsigned long)std::numeric_limits<uint>::max()))
        {
            return false;
        }

        PageSTM32::self->OnConfirmUpgradeEnd((int)size, (uint)crc32);
        return true;
    }
    else SU_BEGIN_WITH("ERROR")
        PageSTM32::self->OnError();
        return true;
    }

    return false;
}


bool SCPI::FuncInfo(pchar command)
{
    PageDebug::self->labelSTM32->SetLabel(command);
    PageDebug::self->labelSTM32->Refresh();
    PageDebug::self->labelSTM32->Update();

    return true;
}

