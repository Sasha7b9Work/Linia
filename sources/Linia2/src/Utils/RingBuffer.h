// 2025/10/23 11:49:23 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#pragma once
#include "Utils/Buffer.h"
#include <mutex>


class RingBuffer
{
public:
    bool Push(char);
    char Pop();
    bool IsEmpty() const;
private:
    static const int SIZE = 1024;
    char buffer[SIZE];
    int in = 0;                 // Сюда ложим очередной байт
    int out = 0;                // А отсюда считываем
    int count = 0;              // Количество байт в буфере
    mutable std::mutex mutex;
};
