# Исправленные баги — Линия 2

## 1. ✅ `Utils/Log.cpp:136,155,174,208`, `IPPP/Real/RealDevice.cpp:95`, `IPPP/Emulator/EmulatorDevice.cpp:60` — `vsprintf` без проверки размера буфера (было 9/10)

Исправлено: 10.12.2026

```cpp
char message[1024];
std::va_list args;
va_start(args, format);
std::vsnprintf(message, sizeof(message), format, args); // было: std::vsprintf(message, format, args)
```

**Файлы:** `Utils/Log.cpp:136` (`Error`), `:155` (`ErrorTrace`), `:174` (`Write`), `:208` (`WriteTrace`), `IPPP/Real/RealDevice.cpp:95` (`SendCommand`), `IPPP/Emulator/EmulatorDevice.cpp:60` (`SendCommand`).

**Причина:** `vsprintf` не контролирует размер приёмного буфера; строка с аргументами длиннее 1023 байт переполняла стек.

**Исправление:** все 6 вызовов заменены на `vsnprintf(message, sizeof(message), format, args)`. Дополнительно устранён тот же дефект в `Log::LogMCU` (`Utils/Log.cpp:194`): `std::sprintf(buffer, "%s : %s", ...)` заменён на `std::snprintf(buffer, sizeof(buffer), ...)`.

**Проверка:** сборка Debug и Release под Windows — успешно; предупреждений в изменённых файлах нет.

## 2. ✅ `IPPP/SCPI/SCPI.cpp:75-82` — `Push` без контроля границ, переполнение буфера приёма (было 8/10)

Исправлено: 10.12.2026

```cpp
void SCPI::BufferSCPI::Push(uint8 byte)
{
    if (pointer >= SIZE)
    {
        // Буфер заполнен без завершённого сообщения - отбрасываем накопленные данные
        Clear();
    }

    buffer[pointer++] = byte;
}
```

**Файлы:** `IPPP/SCPI/SCPI.cpp:75-82` (`Push`).

**Причина:** байты из `RingBuffer` перекладывались в `buffer[SIZE = 1024]` по одному без проверки `pointer < SIZE`. Если в потоке встречалось `':'`, но не приходило завершающего `'\0'`, `ExistMessage()` не очищал буфер, и после 1024 байт `Push` писал за пределы массива — порча соседних полей объекта.

**Исправление:** при заполнении буфера накопленные данные без завершённого сообщения сбрасываются через `Clear()`, запись продолжается с начала массива — выхода за границу больше нет. `GetMessage()` дополнительной защиты не потребовал: он вызывается только после `ExistMessage()`, которая возвращает `true` лишь при наличии `'\0'` в буфере.

**Проверка:** сборка Debug и Release под Windows — успешно, ошибок нет (логи содержат только прежние предупреждения C4710 «function not inlined»).

