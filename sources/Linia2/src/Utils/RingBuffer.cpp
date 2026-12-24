// 2025/10/23 11:56:23 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Utils/RingBuffer.h"


bool RingBuffer::Push(char byte)
{
    std::lock_guard<std::mutex> lock(mutex);

    if (count == SIZE)
    {
        return false;
    }

    buffer[in] = byte;

    if (++in == SIZE)
    {
        in = 0;
    }

    count++;

    return true;
}


char RingBuffer::Pop()
{
    std::lock_guard<std::mutex> lock(mutex);

    if (count == 0)
    {
        return 0;
    }

    char result = buffer[out];

    if (++out == SIZE)
    {
        out = 0;
    }

    count--;

    return result;
}


bool RingBuffer::IsEmpty() const
{
    std::lock_guard<std::mutex> lock(mutex);

    return count == 0;
}
