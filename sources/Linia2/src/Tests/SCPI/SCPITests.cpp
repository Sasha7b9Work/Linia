// 2025/10/23 15:26:25 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/SCPI/SCPITests.h"
#include "IPPP/SCPI/SCPI.h"
#include <cstring>


namespace SCPI
{
    class BufferSCPI;
    extern BufferSCPI buffer;
}


namespace
{
    bool SCPITest_PinInState0()
    {
        return SCPI::ProcessMessage(":PININ:3000V:STATE 0");
    }


    bool SCPITest_PinInState1()
    {
        return SCPI::ProcessMessage(":PININ:3000V:STATE 1");
    }


    bool SCPITest_Ping()
    {
        return SCPI::ProcessMessage(":PING");
    }


    bool SCPITest_UnknownRejected()
    {
        if (SCPI::ProcessMessage(":UNKNOWN:COMMAND"))           return false;

        return true;
    }


    bool SCPITest_PinInInvalidRejected()
    {
        // Недостаточно слов в команде
        if (SCPI::ProcessMessage(":PININ:3000V:STATE"))         return false;

        // Неизвестный вывод
        if (SCPI::ProcessMessage(":PININ:UNKNOWN:STATE 0"))     return false;

        return true;
    }


    bool SCPITest_UpgradeInvalidRejected()
    {
        if (SCPI::ProcessMessage(":UPGRADE:HEAD 1"))                    return false;
        if (SCPI::ProcessMessage(":UPGRADE:HEAD 1 100"))                return false;
        if (SCPI::ProcessMessage(":UPGRADE:HEAD 1 100 AABB junk"))      return false;
        if (SCPI::ProcessMessage(":UPGRADE:CONTENT 1"))                 return false;
        if (SCPI::ProcessMessage(":UPGRADE:END 1"))                     return false;

        return true;
    }


    bool SCPITest_RemoveMessageNoOvercopy()
    {
        uint8 filler[1024];
        std::memset(filler, 'A', sizeof(filler));

        SCPI::OnEventCallback(filler, (int)sizeof(filler));
        SCPI::ApplicationTask();

        uint8 message[] = { ':', 'P', 'I', 'N', 'G', '\0' };

        SCPI::OnEventCallback(message, (int)sizeof(message));

        if (!SCPI::ApplicationTask())
        {
            LOG_ERROR("SCPI: сообщение PING не обработано из буфера приёма");

            return false;
        }

        const unsigned char *raw = reinterpret_cast<const unsigned char *>(&SCPI::buffer);

        if (raw[0] != ':')
        {
            LOG_ERROR("SCPI: RemoveMessage перезаписал начало буфера: 0x%02X", (int)raw[0]);

            return false;
        }

        return true;
    }
}


const Tests::TestGroup &SCPITests::Group()
{
    static const Tests::TestGroup group
    {
        wxT("Тесты SCPI"),
        {
            { wxT("PININ state 0"),           SCPITest_PinInState0,
                wxT("Команда :PININ:3000V:STATE 0 принимается") },
            { wxT("PININ state 1"),           SCPITest_PinInState1,
                wxT("Команда :PININ:3000V:STATE 1 принимается") },
            { wxT("PING"),                    SCPITest_Ping,
                wxT("Команда :PING принимается") },
            { wxT("Unknown rejected"),        SCPITest_UnknownRejected,
                wxT("Неизвестная SCPI-команда отклоняется") },
            { wxT("PININ invalid rejected"),  SCPITest_PinInInvalidRejected,
                wxT("Некорректные команды PININ (мало слов, неизвестный вывод) отклоняются") },
            { wxT("UPGRADE invalid rejected"), SCPITest_UpgradeInvalidRejected,
                wxT("Команды UPGRADE с неполными или лишними параметрами отклоняются") },
            { wxT("RemoveMessage без лишнего копирования"), SCPITest_RemoveMessageNoOvercopy,
                wxT("Удаление обработанного сообщения не копирует данные за его пределами") },
        }
    };

    return group;
}

