#include "doctest.h"
#include "defines.h"
#include "Utils/BufferOSDP.h"

#include <string>


TEST_CASE("BufferOSDP: a new buffer is empty and not full")
{
    BufferOSDP buffer(8);

    CHECK(buffer.IsEmpty() == true);
    CHECK(buffer.IsFull() == false);
}


TEST_CASE("BufferOSDP: Append stores bytes in order")
{
    BufferOSDP buffer(8);

    buffer.Append('a');
    buffer.Append('b');
    buffer.Append('c');

    CHECK(buffer.IsEmpty() == false);
    CHECK(buffer.IsFull() == false);
    CHECK(buffer[0] == 'a');
    CHECK(buffer[1] == 'b');
    CHECK(buffer[2] == 'c');
}


TEST_CASE("BufferOSDP: becomes full exactly at the capacity")
{
    BufferOSDP buffer(4);

    buffer.Append('1');
    buffer.Append('2');
    buffer.Append('3');
    CHECK(buffer.IsFull() == false);

    buffer.Append('4');
    CHECK(buffer.IsFull() == true);
    CHECK(buffer.IsEmpty() == false);
}


TEST_CASE("BufferOSDP: grows automatically when full")
{
    BufferOSDP buffer(4);

    buffer.Append('1');
    buffer.Append('2');
    buffer.Append('3');
    buffer.Append('4');

    buffer.Append('5');             // triggers reallocation

    CHECK(buffer.IsFull() == false);
    CHECK(buffer.IsEmpty() == false);
    CHECK(buffer[0] == '1');
    CHECK(buffer[3] == '4');
    CHECK(buffer[4] == '5');
}


TEST_CASE("BufferOSDP: keeps growing on a long stream")
{
    BufferOSDP buffer(4);

    for (int i = 0; i < 2100; i++)
    {
        buffer.Append('x');
    }

    CHECK(buffer.IsFull() == false);
    CHECK(buffer[0] == 'x');
}


TEST_CASE("BufferOSDP: FirstPosition finds the first occurrence")
{
    BufferOSDP buffer(8);

    buffer.Append('h');
    buffer.Append('e');
    buffer.Append('l');
    buffer.Append('l');
    buffer.Append('o');

    CHECK(buffer.FirstPosition('h') == 0);
    CHECK(buffer.FirstPosition('l') == 2);      // the first 'l', not the second
    CHECK(buffer.FirstPosition('o') == 4);
}


TEST_CASE("BufferOSDP: FirstPosition returns -1 when the symbol is absent")
{
    BufferOSDP buffer(8);

    buffer.Append('a');
    buffer.Append('b');

    CHECK(buffer.FirstPosition('z') == -1);
    CHECK(buffer.FirstPosition('\0') == -1);
}


TEST_CASE("BufferOSDP: FirstPosition on an empty buffer")
{
    BufferOSDP buffer(8);

    CHECK(buffer.IsEmpty() == true);
    CHECK(buffer.FirstPosition('a') == -1);
}


TEST_CASE("BufferOSDP: RemoveFirst shifts the remaining data")
{
    BufferOSDP buffer(8);

    buffer.Append('a');
    buffer.Append('b');
    buffer.Append('c');
    buffer.Append('d');

    buffer.RemoveFirst(2);

    CHECK(buffer.IsEmpty() == false);
    CHECK(buffer[0] == 'c');
    CHECK(buffer[1] == 'd');
    CHECK(buffer.FirstPosition('a') == -1);
    CHECK(buffer.FirstPosition('c') == 0);
}


TEST_CASE("BufferOSDP: RemoveFirst(0) keeps the data")
{
    BufferOSDP buffer(8);

    buffer.Append('a');
    buffer.Append('b');

    buffer.RemoveFirst(0);

    CHECK(buffer.IsEmpty() == false);
    CHECK(buffer[0] == 'a');
    CHECK(buffer[1] == 'b');
}


TEST_CASE("BufferOSDP: RemoveFirst with the exact size empties the buffer")
{
    BufferOSDP buffer(8);

    buffer.Append('a');
    buffer.Append('b');

    buffer.RemoveFirst(2);

    CHECK(buffer.IsEmpty() == true);
}


TEST_CASE("BufferOSDP: RemoveFirst larger than the size just empties the buffer")
{
    BufferOSDP buffer(8);

    buffer.Append('a');
    buffer.Append('b');

    buffer.RemoveFirst(100);

    CHECK(buffer.IsEmpty() == true);
}


TEST_CASE("BufferOSDP: an empty buffer accepts RemoveFirst repeatedly")
{
    BufferOSDP buffer(8);

    buffer.RemoveFirst(10);
    CHECK(buffer.IsEmpty() == true);

    buffer.RemoveFirst(10);
    CHECK(buffer.IsEmpty() == true);
}


TEST_CASE("BufferOSDP: Data returns a pointer into the buffer")
{
    BufferOSDP buffer(8);

    buffer.Append('a');
    buffer.Append('b');
    buffer.Append('c');

    CHECK(std::string(buffer.Data(0), 3) == "abc");
    CHECK(std::string(buffer.Data(1), 2) == "bc");
    CHECK(std::string(buffer.Data(2), 1) == "c");
    CHECK(buffer.Data(0) == &buffer[0]);
}


TEST_CASE("BufferOSDP: zero capacity grows on the first Append")
{
    BufferOSDP buffer(0);

    CHECK(buffer.IsEmpty() == true);
    CHECK(buffer.IsFull() == true);

    buffer.Append('x');

    CHECK(buffer.IsEmpty() == false);
    CHECK(buffer.IsFull() == false);
    CHECK(buffer[0] == 'x');
}


TEST_CASE("BufferOSDP: destruction of an allocated buffer does not crash")
{
    BufferOSDP *buffer = new BufferOSDP(16);

    buffer->Append('q');

    delete buffer;

    CHECK(true);
}
