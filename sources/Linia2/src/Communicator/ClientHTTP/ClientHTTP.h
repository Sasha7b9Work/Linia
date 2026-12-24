// 2026/08/24 13:15:51 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#pragma once

#include <string>
#include <functional>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <memory>
#include <map>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    #include <unistd.h>
#endif

class ClientHTTP
{
public:
    ClientHTTP(const std::string &server_host, int server_port, int _connect_timeout_ms = 3000);
    ~ClientHTTP();

    void Connect();

    void ChangedAddressIP();

    void Disconnect();

    // Отправка сообщения (асинхронная)
    void SendMessage(const std::string &message);

    // Отправка сообщения с уровнем логирования
    void SendLogMessage(const std::string &level, const std::string &message);

    // Отправка сообщения с дополнительными данными
    void SendLogWithData(const std::string &level, const std::string &message, const std::map<std::string, std::string> &additional_data);

    // Включение/отключение логирования
    void SetEnabled(bool enabled);

    // Получение статистики
    size_t GetPendingMessagesCount();
    size_t GetSentMessagesCount();
    size_t GetFailedMessagesCount();

    // Установка максимального размера очереди (0 - без ограничения)
    void SetMaxQueueSize(size_t max_size);

private:

    ClientHTTP(const ClientHTTP &) = delete;
    ClientHTTP &operator=(const ClientHTTP &) = delete;
    ClientHTTP(ClientHTTP &&) = delete;
    ClientHTTP &operator=(ClientHTTP &&) = delete;

    void WorkerThread();
    bool SendHttpRequest(const std::string &body);
    std::string CreateJsonMessage(const std::string &level, const std::string &message, const std::map<std::string, std::string> &additional_data);
    void InitializeSockets();
    void CleanupSockets();
    std::string EscapeJson(const std::string &);

    std::string server_host;
    int server_port;
    int connect_timeout_ms;
    std::atomic<bool> enabled = true;
    std::atomic<bool> running = true;

    std::queue<std::string> message_queue;
    std::mutex queue_mutex;
    std::condition_variable queue_cv;
    std::thread worker;

    // Статистика
    std::atomic<size_t> sent_count = 0;
    std::atomic<size_t> failed_count = 0;
    size_t max_queue_size = 1000;

    // Для Windows - инициализация Winsock
    static bool winsock_initialized;
    static std::mutex winsock_mutex;

    std::string addressIP{""};
};
