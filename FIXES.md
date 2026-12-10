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

## 3. ✅ `Settings/FileJSON.cpp:145,187,212` — результат `FindMember()` разыменовывался без проверки на `MemberEnd()` (было 7/10)

Исправлено: 10.12.2026

```cpp
rapidjson::Value::ConstMemberIterator it = document.FindMember(key1);

if (it != document.MemberEnd() && it->value.IsObject())
{
    rapidjson::Value::ConstMemberIterator member = it->value.FindMember(key2);

    if (member != it->value.MemberEnd() && member->value.IsInt())
    {
        return member->value.GetInt();
    }
}
```

**Файлы:** `Settings/FileJSON.cpp:141-163` (`GetIntValue(key1, key2)`), `:183-205` (`GetStringValue(key1, key2)`), `:208-235` (`GetStringValue(key1, key2, key3)`).

**Причина:** в отличие от одноуровневых версий (`:81`, `:166`), где результат `FindMember` сравнивается с `MemberEnd()`, здесь итератор разыменовывался сразу. Если ключа `key1` (или `key2`) в файле нет, итератор указывает за последний элемент и чтение `it->value` выходит за пределы массива — неопределённое поведение вплоть до падения при загрузке конфигурации.

**Исправление:** перед каждым разыменованием добавлено сравнение с `MemberEnd()`; вложенные итераторы вынесены в отдельные переменные `member`/`member2`/`member3`, чтобы `MemberEnd()` всегда брался у соответствующего объекта. Проверки `HasMember` заменены эквивалентными проверками результата `FindMember`.

**Проверка:** сборка Debug и Release под Windows — успешно, ошибок нет.

## 4. ✅ `Communicator/ComPort/ComPort.cpp:250-258` — `WaitWord()` зацикливается навсегда, если слово не пришло (было 7/10)

Исправлено: 10.12.2026

```cpp
void ComPort::WaitWord(int num_word, pchar word)
{
    // Ограничение ожидания, чтобы не зависнуть навсегда при отсутствии ответа устройства
    static const int64 TIMEOUT_MS = 3000;

    int64 time_start = Timer::CurrentTimeMS();

    while (lastAnswer.GetWord(num_word, " ") != word)
    {
        if (!IsConnected() || (Timer::CurrentTimeMS() - time_start) >= TIMEOUT_MS)
        {
            LOG_ERROR("Timeout waiting word \"%s\"", word);

            break;
        }

        UpdateConnected();
    }

    lastAnswer.Set("");
}
```

**Файлы:** `Communicator/ComPort/ComPort.cpp:250-270` (`WaitWord`). Добавлен `#include "Utils/Timer.h"`.

**Причина:** `lastAnswer` обновляется только при приёме данных (`:171`). Если устройство не отвечает, отключено или ответ не содержит ожидаемого слова, цикл не завершается: `UpdateConnected()` при `IsConnected() == false` сразу выходит (`:145-147`), `lastAnswer` не меняется — вечный холостой цикл в потоке GUI (приложение «зависает»).

**Исправление:** ожидание ограничено таймаутом 3000 мс (как в сетевом коде проекта) и прерывается при разрыве соединения; при срабатывании условия в лог пишется ошибка. После выхода `lastAnswer` по-прежнему очищается.

**Проверка:** сборка Debug и Release под Windows — успешно, ошибок нет.

## 5. ✅ `Utils/StringUtils.cpp:110-116` — `SplitToWords` копирует строку в стековый буфер без контроля длины (было 7/10)

Исправлено: 10.12.2026

```cpp
void SU::SplitToWords(const wxString &str, Words &words, pchar delimiters)
{
    words.Clear();

    wxArrayString tokens = wxStringTokenize(str, delimiters);

    for (const wxString &token : tokens)
    {
        words.Push(token.ToUTF8().data());
    }
}
```

**Файлы:** `Utils/StringUtils.cpp:110-121` (`SplitToWords`).

**Причина:** строка копировалась в стековый `char buf[1024]` через `std::strcpy` без проверки длины: строка длиннее 1023 байт переполняла стек. Функция вызывается, в частности, из `Settings/FileJSON.cpp:104` (`GetVector3`) со значением из внешнего JSON-файла, то есть переполнение достижимо через содержимое файла.

**Исправление:** промежуточный буфер убран; разбор выполняется через `wxStringTokenize` (те же делимитеры и семантика `strtok`), результат перекладывается в `Words`. Тот же механизм уже используется в конструкторе `Words`. Строка любой длины обрабатывается без выделения буфера фиксированного размера на стеке.

**Проверка:** сборка Debug и Release под Windows — успешно, ошибок нет. Первая попытка с `token.c_str()` не собралась (`wxCStrData` не конвертируется в `std::string`) — использован `ToUTF8().data()`, как в `Words::At`.

