// 2025/10/23 15:26:25 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/SCPI/SCPITests.h"
#include "IPPP/SCPI/SCPI.h"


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
}


const Tests::TestGroup &SCPITests::Group()
{
    static const Tests::TestGroup group
    {
        L("Тесты SCPI"),
        {
            { L("PININ state 0"),           SCPITest_PinInState0 },
            { L("PININ state 1"),           SCPITest_PinInState1 },
            { L("PING"),                    SCPITest_Ping },
            { L("Unknown rejected"),        SCPITest_UnknownRejected },
            { L("PININ invalid rejected"),  SCPITest_PinInInvalidRejected },
        }
    };

    return group;
}

