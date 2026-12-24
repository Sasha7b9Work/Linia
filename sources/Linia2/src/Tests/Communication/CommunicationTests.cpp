// 2026/12/24 11:15:00 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/Communication/CommunicationTests.h"
#include "Communicator/ClientHTTP/ClientHTTP.h"
#include <chrono>
#include <thread>


namespace
{
    bool CommTest_QueueMutexNotHeldDuringBackoff()
    {
        ClientHTTP client("127.0.0.1", 1, 200);

        client.SendMessage("test");

        const auto wait_start = std::chrono::steady_clock::now();

        while ((client.GetFailedMessagesCount() == 0) &&
               (std::chrono::steady_clock::now() - wait_start < std::chrono::seconds(2)))
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }

        if (client.GetFailedMessagesCount() == 0)
        {
            LOG_ERROR("Тест ClientHTTP: не удалось получить ошибку отправки");

            return false;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));

        const auto start = std::chrono::steady_clock::now();
        client.GetPendingMessagesCount();
        const auto elapsed = std::chrono::steady_clock::now() - start;

        if (elapsed > std::chrono::milliseconds(300))
        {
            LOG_ERROR("Тест ClientHTTP: queue_mutex удерживается во время паузы %lld мс",
                (long long)std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());

            return false;
        }

        return true;
    }


    bool CommTest_ConnectTimeout()
    {
        ClientHTTP client("203.0.113.1", 8080, 200);

        const auto start = std::chrono::steady_clock::now();

        client.SendMessage("test");

        while ((client.GetFailedMessagesCount() == 0) &&
               (std::chrono::steady_clock::now() - start < std::chrono::milliseconds(1500)))
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }

        const auto elapsed = std::chrono::steady_clock::now() - start;

        if (client.GetFailedMessagesCount() == 0)
        {
            LOG_ERROR("Тест ClientHTTP: connect не прервался по таймауту за %lld мс",
                (long long)std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());

            return false;
        }

        return true;
    }
}


const Tests::TestGroup &CommunicationTests::Group()
{
    static const Tests::TestGroup group
    {
        wxT("Тесты коммуникаций"),
        {
            { wxT("ClientHTTP: блокировка очереди"), CommTest_QueueMutexNotHeldDuringBackoff,
                wxT("Пауза после ошибки отправки не удерживает queue_mutex") },
            { wxT("ClientHTTP: таймаут connect"),    CommTest_ConnectTimeout,
                wxT("Подключение к недоступному хосту прерывается по таймауту") },
        }
    };

    return group;
}

