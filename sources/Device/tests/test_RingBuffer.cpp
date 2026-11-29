#include "doctest.h"
#include "defines.h"
#include "Utils/RingBuffer.h"


// The capacity is a private constant of RingBuffer and equals 1024.
static const int RING_CAPACITY = 1024;


TEST_CASE("RingBuffer: a freshly created buffer is empty")
{
    RingBuffer buffer;

    CHECK(buffer.IsEmpty() == true);
}


TEST_CASE("RingBuffer: Pop on an empty buffer returns 0")
{
    RingBuffer buffer;

    CHECK(buffer.Pop() == 0);
    CHECK(buffer.IsEmpty() == true);
}


TEST_CASE("RingBuffer: keeps FIFO order")
{
    RingBuffer buffer;

    buffer.Append(1);
    buffer.Append(2);
    buffer.Append(3);

    CHECK(buffer.IsEmpty() == false);

    CHECK(buffer.Pop() == 1);
    CHECK(buffer.Pop() == 2);
    CHECK(buffer.Pop() == 3);

    CHECK(buffer.IsEmpty() == true);
}


TEST_CASE("RingBuffer: stores the whole uint8 range")
{
    const uint8 values[] = { 0, 1, 127, 128, 200, 254, 255 };

    RingBuffer buffer;

    for (uint i = 0; i < sizeof(values); i++)
    {
        buffer.Append(values[i]);
    }

    for (uint i = 0; i < sizeof(values); i++)
    {
        CHECK(buffer.Pop() == values[i]);
    }

    CHECK(buffer.IsEmpty() == true);
}


TEST_CASE("RingBuffer: interleaved Append/Pop keeps the order")
{
    RingBuffer buffer;

    for (int i = 0; i < 200; i++)
    {
        buffer.Append(static_cast<uint8>(i));

        CHECK(buffer.IsEmpty() == false);
        CHECK(buffer.Pop() == static_cast<uint8>(i));
        CHECK(buffer.IsEmpty() == true);
    }
}


TEST_CASE("RingBuffer: survives repeated index wrap-around")
{
    RingBuffer buffer;

    // three thousand one-in-one-out cycles: both indices wrap several times
    for (int i = 0; i < 3000; i++)
    {
        buffer.Append(static_cast<uint8>(i & 0xFF));

        CHECK(buffer.IsEmpty() == false);
        CHECK(buffer.Pop() == static_cast<uint8>(i & 0xFF));
        CHECK(buffer.IsEmpty() == true);
    }
}


TEST_CASE("RingBuffer: a full turn of the ring keeps the order")
{
    RingBuffer buffer;

    // one element less than CAPACITY, because there is no full flag
    for (int i = 0; i < RING_CAPACITY - 1; i++)
    {
        buffer.Append(static_cast<uint8>(i & 0xFF));
    }

    CHECK(buffer.IsEmpty() == false);

    for (int i = 0; i < RING_CAPACITY - 1; i++)
    {
        CHECK(buffer.Pop() == static_cast<uint8>(i & 0xFF));
    }

    CHECK(buffer.IsEmpty() == true);

    // the write index has reached the last cell, the next Append wraps it to 0
    buffer.Append(7);
    CHECK(buffer.IsEmpty() == false);
    CHECK(buffer.Pop() == 7);
    CHECK(buffer.IsEmpty() == true);
}


TEST_CASE("RingBuffer: partial drain followed by new data")
{
    RingBuffer buffer;

    for (int i = 0; i < 700; i++)
    {
        buffer.Append(static_cast<uint8>(i & 0xFF));
    }

    for (int i = 0; i < 500; i++)
    {
        CHECK(buffer.Pop() == static_cast<uint8>(i & 0xFF));
    }

    // 800 bytes on top of the 200 still buffered: occupancy 1000 < 1024,
    // the write index wraps around the end of the ring
    for (int i = 0; i < 800; i++)
    {
        buffer.Append(static_cast<uint8>(200 + (i % 50)));
    }

    for (int i = 500; i < 700; i++)
    {
        CHECK(buffer.Pop() == static_cast<uint8>(i & 0xFF));
    }

    for (int i = 0; i < 800; i++)
    {
        CHECK(buffer.Pop() == static_cast<uint8>(200 + (i % 50)));
    }

    CHECK(buffer.IsEmpty() == true);
}


TEST_CASE("RingBuffer: overflow without Pop is not detected (known limitation)")
{
    // There is no "full" flag, so after exactly CAPACITY appends the write and
    // read indices become equal again and the buffer reports itself as empty.
    // This test pins down the current behaviour, it is not a desired feature.
    RingBuffer buffer;

    for (int i = 0; i < RING_CAPACITY; i++)
    {
        buffer.Append(0xAA);
    }

    CHECK(buffer.IsEmpty() == true);
}
