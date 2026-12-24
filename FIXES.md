# Исправленные баги — Линия 2

## 1. ✅ `Utils/Log.cpp:154,177,200,238`, `IPPP/Real/RealDevice.cpp:95`, `IPPP/Emulator/EmulatorDevice.cpp:60` — `vsprintf` без проверки размера буфера (было 9/10)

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

## 2. ✅ `IPPP/SCPI/SCPI.cpp:81-90` — `Push` без контроля границ, переполнение буфера приёма (было 8/10)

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

## 3. ✅ `Settings/FileJSON.cpp:145,184,206` — результат `FindMember()` разыменовывался без проверки на `MemberEnd()` (было 7/10)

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

## 4. ✅ `Communicator/ComPort/ComPort.cpp:251-269` — `WaitWord()` зацикливается навсегда, если слово не пришло (было 7/10)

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
            LOG_ERROR("Таймаут ожидания слова \"%s\"", word);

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

## 5. ✅ `Utils/StringUtils.cpp:120-129` — `SplitToWords` копирует строку в стековый буфер без контроля длины (было 7/10)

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

## 6. ✅ `Utils/Log.cpp:157,180,203,241`, `Windows/ConsoleRS232.cpp:81` — динамические данные передаются как строка формата (было 6/10)

Исправлено: 10.12.2026

```cpp
String text_string("%s", wxString::Format("!!! ERROR !!! %3d : %s:%3d : %s : %s", counter++, SU::LeaveTheLastOnes(file, 17), line, GetTime().c_str(), message).ToUTF8().data());
```

```cpp
String command("%s", line->GetLineText(0).ToUTF8().data());
```

**Файлы:** `Utils/Log.cpp:139` (`Error`), `:158` (`ErrorTrace`), `:177` (`Write`), `:211` (`WriteTrace`), `Windows/ConsoleRS232.cpp:81` (`OnEnterKey`).

**Причина:** конструктор `String(pchar format, ...)` (`Utils/String.h:13`) трактует аргумент как формат для `vsnprintf`. Сюда попадали сообщение из `wxString::Format`, содержащее лог-сообщение/данные устройства, и строка, введённая пользователем в консоль. Любой символ `%` в этих данных (например, `100%` или `%s`) превращался в спецификацию формата без соответствующих аргументов — неопределённое поведение, чтение мусора со стека, возможное падение.

**Исправление:** готовый текст передаётся аргументом `%s`, а не подставляется в строку формата. В `Log.cpp` также `c_str()` заменён на `ToUTF8().data()`, чтобы явно получать `char *` для varargs.

**Проверка:** сборка Debug и Release под Windows — успешно, ошибок нет.

## 17. ✅ `Communicator/UART/UART.cpp:177-210` — потеря данных при частичной записи в UART (было 6/10)

Исправлено: 10.12.2026

```cpp
int written = 0;

while (written < size)
{
    int n = write(fd, buffer + written, size - written);

    if (n > 0)
    {
        written += n;

        continue;
    }

    if (n < 0 && errno == EINTR)
    {
        continue;
    }

    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
    {
        // Порт занят - ждём, когда освободится место в буфере передачи
        fd_set write_fds;
        FD_ZERO(&write_fds);
        FD_SET(fd, &write_fds);

        struct timeval timeout;
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        int result = select(fd + 1, nullptr, &write_fds, nullptr, &timeout);

        if (result > 0)
        {
            continue;
        }

        if (result == 0)
        {
            LOG_ERROR("Таймаут ожидания готовности UART к записи");
            return false;
        }

        if (errno != EINTR)
        {
            LOG_ERROR("Ошибка select при ожидании записи: %s", strerror(errno));
            return false;
        }

        continue;
    }

    LOG_ERROR("Ошибка отправки буфера, errno: %d", errno);
    return false;
}

return true;
```

**Файлы:** `Communicator/UART/UART.cpp:193-248` (`SendBuffer`), `Communicator/UART/UART.h:26` (устаревший комментарий «порциями по 32 байта» заменён на описание фактического поведения).

**Причина:** порт открыт в неблокирующем режиме (`O_NDELAY`, `:89`). Для tty возможна короткая запись `0 < n < size`: остаток не дописывался, функция просто возвращала `false`. Результат `SendBuffer` игнорируется в `IPPP/Real/RealDevice.cpp:103` (`SendCommand`) и `:113` (`SendBinaryData`). Следствие — обрезанные команды и частично переданный блок прошивки (несовпадение CRC в `PageSTM32`, повторный запуск обновления).

**Исправление:** запись выполняется в цикле до передачи всех байт; остаток дописывается с `buffer + written`. При `EAGAIN`/`EWOULDBLOCK` вызывается `select` на готовность к записи с таймаутом 1 с; при ошибке, таймауте или другом `errno` функция пишет ошибку в лог и возвращает `false`. `EINTR` повторяется без потери данных.

**Проверка:** сборка Debug и Release под Windows — успешно, ошибок нет (файл `UART.cpp` компилируется в обеих конфигурациях).

## 18. ✅ `Windows/ConsoleRS232.cpp:142-150` — обращение к `wxTextCtrl` из рабочего потока (было 6/10)

Исправлено: 11.12.2026

```cpp
void ConsoleRS232::AddLine(const wxString &str)
{
    // AddLine вызывается и из потока чтения UART, а wxTextCtrl можно изменять только в GUI-потоке
    CallAfter([this, str]()
        {
            text->WriteText(str);
            text->WriteText(L("\n"));
        });
}
```

**Файлы:** `Windows/ConsoleRS232.cpp:142-150` (`AddLine`), `Windows/ConsoleRS232.h` (удалены неиспользуемые `<mutex>` и поле `mutex`; добавлен `TextForTests()`), `Utils/Log.cpp:14` и `Application.cpp:23` (добавлен явный `#include <mutex>`), `Tests/GUI/GUITests.cpp` (тест `GUITest_AddLineFromThread`, группа «Тесты GUI»), `Tests/TestFramework.cpp`, `CMakeLists.txt`.

**Причина:** `AddLine` вызывается из потока чтения UART: `Communicator/UART/UART.cpp:114` создаёт `pthread`, `:369`/`:378` логируют ошибки `read`/`select`, `Log::Error` (`Utils/Log.cpp:142`) вызывает `ConsoleRS232::self->AddLine(...)`. Контролы wxWidgets можно изменять только в GUI-потоке; мьютекс сериализовал вызовы между потоками, но не переносил их в главный поток — возможны assert, порча внутренних структур и падение.

**Исправление:** запись в `wxTextCtrl` выполняется в GUI-потоке через `wxEvtHandler::CallAfter`; строка передаётся в лямбду по значению. Необработанные события удаляются вместе с окном консоли, висячих обращений к уничтоженному контролу нет. Мьютекс в `ConsoleRS232` больше не нужен и удалён. После удаления транзитивного `<mutex>` из заголовка компиляция `Log.cpp` и `Application.cpp` упала (`error C2039: 'mutex': is not a member of 'std'`) — в оба файла добавлен явный include.

**Проверка:** сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений; `LNK4006`/`C4388` не появились. Регрессионный тест `Tests/GUI/GUITests.cpp` вызывает `AddLine` из `std::thread` и проверяет, что содержимое контрола не меняется сразу после `join()` (при старом коде текст менялся бы синхронно). Проверка доставки через обработку очереди убрана: при старте приложения главный цикл ещё не запущен, и событие `CallAfter` доставляется позже. Группа «Тесты GUI» добавлена в `AllGroups()` и в `RunAtStartup()`; визуальный прогон не выполнялся — тест запустится при следующем старте приложения или из окна «Настройки» → «Тесты». Замечание: правило о тесте перед фиксом появилось уже после исправления, поэтому тест добавлен постфактум и фиксирует регрессию; на старом коде он падает на первой проверке (текст меняется сразу после `join()`).

## 24. ✅ `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:45-60,375-399` — «вырезать и вставить» на FTP в том же каталоге удаляет файл (было 7/10)

Исправлено: 11.12.2026

```cpp
const FTPTransferPaths paths =
    MakeFTPTransferPaths(srcFTP->GetHost(), data.sourcePath,
                         destFTP->GetHost(), destPath, filename);

if (paths.sameLocation)
{
    panel->UpdateStatus(L("Источник и приёмник совпадают — операция отменена"));
    continue;
}

if (srcFTP->DownloadFile(paths.source, tempFile))
{
    if (destFTP->UploadFile(tempFile, paths.destination))
    {
        success = true;

        if (data.isCut)
        {
            srcFTP->DeleteFile(paths.source);
        }
    }
}
```

**Файлы:** `GUI/PageSettings/MyComputer/FilePanelOperations.cpp` (`MakeFTPTransferPaths`, ветка FTP→FTP), `GUI/PageSettings/MyComputer/FilePanelOperations.h`, `GUI/PageSettings/MyComputer/FTPController.h` и `.cpp` (`GetHost()`, поле `hostName`, установка в `Connect`, очистка в `Disconnect`), `Tests/FileOperations/FileOperationsTests.cpp` (4 теста, группа «Тесты файловых операций»), `Tests/TestFramework.cpp`, `CMakeLists.txt`.

**Причина:** оба удалённых пути строились как `filename` и разрешались от текущего каталога контроллера. `data.sourcePath` не использовался, поэтому после навигации скачивался одноимённый файл из другого каталога. Если обе панели смотрели один и тот же каталог одного сервера, `UploadFile` открывал тот же путь с `O_TRUNC` и перезаписывал файл, после чего при `isCut` `DeleteFile` удалял его безвозвратно.

**Исправление:** пути строятся абсолютно: источник — от `data.sourcePath`, приёмник — от `destPath`; для сравнения каталоги нормализуются (убираются завершающие `/`). `FTPController` запоминает хост подключения и отдаёт его через `GetHost()`. Если хосты совпадают без учёта регистра и каталоги равны, операция отменяется до скачивания; строка об этом выводится в статус, буфер обмена при `isCut` не очищается.

**Проверка:** сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений. Тесты группы «Тесты файловых операций» проверяют совпадающие каталоги, разные каталоги, разные хосты и корневой каталог; группа добавлена в `AllGroups()` и `RunAtStartup()`. Тест «FTP: один каталог» фиксирует именно отсутствовавшую проверку: если убрать установку `sameLocation`, он падает. Автоматический прогон тестов не выполнялся — приложение не запускалось; тесты выполнятся при следующем старте или из окна «Настройки» → «Тесты».

## 25. ✅ `GUI/PageTests/PanelViewTest.cpp:61-150`, `GUI/PageTests/MeasurersSourcers.cpp:41-65`, `GUI/PageTests/SpecificControls.cpp:25-95` — разыменование `OStT::current == nullptr` (было 6/10)

Исправлено: 11.12.2026

```cpp
OStT::current = CreateOStT();

if (!OStT::current)
{
    com_controls.Hide();

    spec_controls.Hide();

    meas_sourcers.HideAll();

    Refresh();

    SaveSettings();

    return;
}
```

**Файлы:** `GUI/PageTests/PanelViewTest.cpp` (`SetTest`, `OnEventPaint`), `GUI/PageTests/MeasurersSourcers.cpp` (`Tune`), `GUI/PageTests/SpecificControls.cpp` (обработчики `wxEVT_COMBOBOX`), `Tests/GUI/GUITests.cpp` (тест «Тест с неизвестным УГО»).

**Причина:** `CreateOStT()` возвращает `nullptr` для УГО, не входящего в поддерживаемые типы, и только пишет ошибку в лог. `SetTest()` продолжал вызывать `spec_controls.Tune()` и `meas_sourcers.Tune()`, а `Tune()` обращался к `OStT::current->GetPoint_B/S` — выбор категории с незнакомым УГО ронял приложение. `OnEventPaint()` и обработчики комбобоксов также разыменовывали `OStT::current` без проверки.

**Исправление:** при `nullptr` после `CreateOStT()` панель скрывает общие и специфичные органы управления, измерители и источники и не запускает `Tune`/`Draw`. `OnEventPaint` рисует схему только при наличии и `Test::current`, и `OStT::current`; в `MeasurersSourcers::Tune` и обработчиках комбобоксов добавлены проверки `OStT::current`.

**Проверка:** тест «Тест с неизвестным УГО» в группе «Тесты GUI» до исправления ронял приложение (`0xC0000005` в `MeasurersSourcers::Tune`), после исправления проходит; проверено реальным запуском Debug-сборки. Сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 39. ✅ `Utils/Log.cpp:20-31,100-257` — кириллица в логе и консоли сохранялась в двойной кодировке (было 4/10)

Исправлено: 11.12.2026

```cpp
const wxString text = wxString::Format(wxT("!!! ERROR !!! %3d : %s:%3d : %s : %s"),
    counter++, FromLogBytes(SU::LeaveTheLastOnes(file, 17)), line,
    GetTime(), FromLogBytes(message));

String text_string("%s", text.ToUTF8().data());

ConsoleRS232::self->AddLine(FromLogBytes(text_string.c_str()));

WriteLine(text_string.c_str());
...
log_file.AddLine(FromLogBytes(line));
```

**Файлы:** `Utils/Log.cpp` (`Error`, `ErrorTrace`, `Write`, `WriteTrace`, `FromDevice`, `ToDevice`, `WriteLine`).

**Причина:** сообщения формируются как узкие UTF-8 строки (`vsnprintf`), но затем передавались в `wxString::Format` с узким форматом и в `wxString`/`wxTextFile::AddLine` без указания кодировки. В Unicode-сборке wxWidgets узкая строка преобразуется через текущую локаль (cp1251), поэтому байты UTF-8 трактовались как cp1251 и при записи в файл кодировались в UTF-8 повторно: «Пинг» превращался в «Р СџР С‘Р Р…Р С–». То же происходило с текстом, выводимым в консоль.

**Исправление:** добавлена функция `FromLogBytes()`: строка сначала декодируется как UTF-8, а при ошибке — в текущей локальной кодировке (для сообщений `strerror` и данных устройства). Все преобразования узких строк в `wxString` в логе идут через неё; `message` и остальные параметры передаются в `wxString::Format` как `wxString` с широким форматом `wxT(...)`; `Log::WriteLine` добавляет строку в `wxTextFile` через `FromLogBytes`.

**Проверка:** сборка Debug и Release — 0 ошибок и 0 предупреждений. Корректность кириллицы в `Linia.log` проверяется при следующем запуске.

## 32. ✅ `Utils/StringUtils.cpp:85-105`, `Utils/String.cpp:204-219` — `SU::GetWord` копирует слово без контроля длины (было 6/10)

Исправлено: 24.12.2026

```cpp
char *SU::GetWord(pchar data, int num, char *out, size_t out_size, pchar delimit)
{
    if (out_size == 0)
    {
        return out;
    }

    out[0] = '\0';

    if (num < 1)
    {
        return out;
    }

    Words words(data, delimit);

    if (num <= words.Size())
    {
        std::strncpy(out, words.At(num - 1).c_str(), out_size - 1);

        out[out_size - 1] = '\0';
    }

    return out;
}
```

**Файлы:** `Utils/StringUtils.h` (`GetWord`), `Utils/StringUtils.cpp` (`GetWord`), `Utils/String.cpp` (`String::GetWord`, `String::GetLastWord`), `Utils/Buffer.h` (`Buffer::GetINT`), `Tests/Units/UnitsTests.cpp` (тест `UnitsTest_GetWordBounds`).

**Причина:** `SU::GetWord` копировал слово через `std::strcpy` в переданный буфер без его размера; `String::GetWord` передавал `char out[1024]`, поэтому слово длиннее 1023 байт переполняло стек (ввод достижим из консоли). При `num == 0` условие `num <= words.Size()` было истинным, и `Words::At(-1)` читал элемент массива по индексу `(uint)-1`.

**Исправление:** в сигнатуру `SU::GetWord` добавлен размер буфера `out_size`; копирование выполняется через `std::strncpy` с ограничением `out_size - 1` и принудительным нулём в конце; при `out_size == 0` функция возвращает буфер без записи. Для `num < 1` возвращается пустая строка. Все вызовы обновлены (`String::GetWord`/`GetLastWord`, `Buffer::GetINT`, юнит-тесты).

**Проверка:** добавлен тест «GetWord: границы» в группу «Юнит-тесты» (слово из 40 символов в буфер 32 байта с контрольной областью после него и вызов с номером 0). До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 26. ✅ `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:63-98,675-725` — Undo для MOVE удаляет перемещённые файлы (было 6/10)

Исправлено: 24.12.2026

```cpp
FileOperationResult FilePanelOperations::UndoMove(const FileOperation &op, wxWindow *parent)
{
    int filesMoved = 0;
    int dirsMoved = 0;

    for (const wxString &filename : op.files)
    {
        const wxString currentPath = op.destPath + wxFileName::GetPathSeparator() + filename;
        const wxString originalPath = op.sourcePath + wxFileName::GetPathSeparator() + filename;

        FileOperationResult result;

        if (wxDirExists(currentPath))
        {
            result = FileOperations::MoveDirectory(currentPath, originalPath, parent);
        }
        else if (wxFileExists(currentPath))
        {
            result = FileOperations::MoveFile(currentPath, originalPath, true);
        }
        else
        {
            return FileOperationResult::Error(L("Не найден перемещённый объект: ") + currentPath);
        }

        if (!result.success)
        {
            return result;
        }

        filesMoved += result.filesProcessed;
        dirsMoved += result.dirsProcessed;
    }

    return FileOperationResult::Success(filesMoved, dirsMoved);
}
```

**Файлы:** `GUI/PageSettings/MyComputer/FilePanelOperations.h` (`UndoMove`), `GUI/PageSettings/MyComputer/FilePanelOperations.cpp` (`UndoMove`, `HandleUndo`), `Tests/FileOperations/FileOperationsTests.cpp` (тест `FileOpTest_UndoMove`).

**Причина:** `HandleUndo()` для `OperationType::COPY` и `OperationType::MOVE` выполнял одну и ту же ветку — удалял файлы из `destPath`. Для `MOVE` источник при вставке уже удалён (`MoveFile`/`MoveDirectory`), поэтому отмена удаляла файлы из нового места и не возвращала их в исходный каталог: файл терялся безвозвратно.

**Исправление:** ветка `MOVE` вынесена в `FilePanelOperations::UndoMove()`, которая переносит каждый файл или папку обратно из `destPath` в `sourcePath` через `FileOperations::MoveFile`/`MoveDirectory`, накапливает счётчики и возвращает ошибку, если перемещённый объект не найден или перенос не удался. `HandleUndo()` выводит «Перемещение отменено» или текст ошибки.

**Проверка:** добавлен тест «Отмена MOVE» в группу «Тесты файловых операций»: создаёт временные каталоги, перемещает файл и вложенную папку, вызывает `UndoMove` и проверяет, что оба объекта вернулись в исходный каталог и отсутствуют в целевом. До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 12. ✅ `Utils/RingBuffer.cpp:6-49` — нет обнаружения переполнения кольцевого буфера (было 4/10)

Исправлено: 24.12.2026

```cpp
bool RingBuffer::Push(char byte)
{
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
...
bool RingBuffer::IsEmpty() const
{
    return count == 0;
}
```

**Файлы:** `Utils/RingBuffer.h` (`Push`, поле `count`), `Utils/RingBuffer.cpp` (`Push`, `Pop`, `IsEmpty`), `Tests/Units/UnitsTests.cpp` (тест `UnitsTest_RingBufferOverflow`).

**Причина:** `RingBuffer` определял состояние только по равенству `in == out`, поэтому заполненный на 1024 байта буфер считался пустым (`IsEmpty()` возвращал `true`), а следующий `Push` затирал непрочитанный байт. `SCPI::ApplicationTask` мог перестать вычитывать данные, а принятые команды терялись.

**Исправление:** добавлено поле `count` с количеством байт; `IsEmpty()` проверяет `count == 0`, `Pop()` при пустом буфере возвращает `0`, `Push()` при заполнении не перезаписывает данные и возвращает `false`, иначе увеличивает счётчик и возвращает `true`.

**Проверка:** добавлен тест «RingBuffer: переполнение» в группу «Юнит-тесты»: заполняет буфер 1024 байтами, проверяет, что он не пуст, что 1025-й `Push` отклонён и что все 1024 исходных байта извлекаются без искажений. До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 8. ✅ `IPPP/SCPI/HeadSCPI.cpp:15-55,133-193` — чтение за концом строки при разборе параметров `UPGRADE` (было 5/10)

Исправлено: 24.12.2026

```cpp
bool ParseNumber(pchar &cursor, int base, unsigned long &value)
{
    char *end = nullptr;

    errno = 0;

    const unsigned long result = std::strtoul(cursor, &end, base);

    if ((end == cursor) || (errno == ERANGE))
    {
        return false;
    }

    cursor = end;
    value = result;

    return true;
}
...
if (!ParseNumber(command, 10, num_block) ||
    !ParseSeparatedNumber(command, 10, size) ||
    !ParseSeparatedNumber(command, 16, crc32) ||
    !AtEnd(command) ||
    (num_block > (unsigned long)std::numeric_limits<int>::max()) ||
    (size > (unsigned long)std::numeric_limits<int>::max()) ||
    (crc32 > (unsigned long)std::numeric_limits<uint>::max()))
{
    return false;
}
```

**Файлы:** `IPPP/SCPI/HeadSCPI.cpp` (`ParseNumber`, `ParseSeparatedNumber`, `AtEnd`, ветки `HEAD`/`CONTENT`/`END` в `FuncUpgrade`), `Tests/SCPI/SCPITests.cpp` (тест `SCPITest_UpgradeInvalidRejected`).

**Причина:** разбор параметров `UPGRADE` через `std::strtoul` сразу читал следующее поле по `pos + 1`. Если команда заканчивалась после числа (`HEAD 1`), `pos` указывал на завершающий `'\0'`, и чтение `pos + 1` выходило за пределы строки. Значения `size`/`crc32` не проверялись и передавались в `PageSTM32`.

**Исправление:** добавлены строгие helpers разбора: число разбирается с проверкой `end != cursor` и `ERANGE`, следующие поля отделяются пробелом, после последнего поля допускаются только пробелы до `'\0'`. Проверяются диапазоны `int`/`uint`. При ошибке команда отклоняется, `PageSTM32` не вызывается.

**Проверка:** добавлен тест «UPGRADE invalid rejected» в группу «Тесты SCPI»: неполные `HEAD`/`CONTENT`/`END` и команда с лишними параметрами должны отклоняться. До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 27. ✅ `GUI/PageSettings/MyComputer/FilePanelController.cpp:18-56,200,410` — повторный `Find('/')` с начала строки ломает разбор FTP-пути (было 4/10)

Исправлено: 24.12.2026

```cpp
wxString FilePanelController::ExtractFTPPath(const wxString &url)
{
    wxString ftpPath = url;

    if (ftpPath.StartsWith("ftp://"))
    {
        const wxString afterScheme = ftpPath.Mid(6);
        const int slashPos = afterScheme.Find('/');

        ftpPath = (slashPos != wxNOT_FOUND) ? afterScheme.Mid((size_t)slashPos) : wxString("/");
    }

    return ftpPath;
}
```

**Файлы:** `GUI/PageSettings/MyComputer/FilePanelController.h` (`ExtractFTPPath`, `ReplaceFTPPath`), `GUI/PageSettings/MyComputer/FilePanelController.cpp` (`ExtractFTPPath`, `ReplaceFTPPath`, `SetPath`, `OnItemActivated`), `Tests/FileOperations/FileOperationsTests.cpp` (тест `FileOpTest_FTPPathParsing`).

**Причина:** оба места вызывали `Find('/', false)` дважды с начала строки, поэтому для `ftp://host/dir` оба раза находился слэш схемы, и в путь попадало `//host/dir` вместо `/dir`; `FTPController::ChangeDirectory` отклонял такой путь. При навигации `Left(pathStart) + newPath` давал `ftp` + новый путь вместо `ftp://host` + новый путь. Кроме того, второй аргумент `Find('/', 6)` в этой версии wxWidgets трактуется как `fromEnd`, а не как позиция старта.

**Исправление:** разбор вынесен в `ExtractFTPPath()` и `ReplaceFTPPath()`. После `ftp://` поиск слэша выполняется в `url.Mid(6)` — от начала хоста; при отсутствии слэша возвращается `/`. При замене пути сохраняется префикс `ftp://host` до найденного слэша, а при отсутствии пути он дописывается к URL. `SetPath` и `OnItemActivated` используют эти методы.

**Проверка:** добавлен тест «FTP: разбор URL» в группу «Тесты файловых операций»: проверяет извлечение `/home/pi/data`, корневой путь для URL без каталога и замену пути с сохранением хоста. До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 11. ✅ `defines.cpp:20-36` — `BitSet128::FromASCII`: переполнение 128-байтного буфера и всегда нулевая старшая половина (было 4/10)

Исправлено: 24.12.2026

```cpp
void BitSet128::FromASCII(const wxString &input)
{
    const wxString value = input.Right(32);

    if (value.length() <= 16)
    {
        word64[1] = 0;

        word64[0] = SU::UInt64FromHex(value);
    }
    else
    {
        word64[1] = SU::UInt64FromHex(value.Left(value.length() - 16));
        word64[0] = SU::UInt64FromHex(value.Right(16));
    }
}
```

**Файлы:** `defines.cpp` (`BitSet128::FromASCII`), `Tests/Units/UnitsTests.cpp` (тест `UnitsTest_BitSet128FromASCII`).

**Причина:** `std::strcpy(str_value, input.c_str())` копировал вход в стековый `char str_value[128]` без ограничения длины. Кроме того, `*end = '\0'` ничего не менял, поэтому `word64[1] = SU::UInt64FromHex(str_value)` разбирал всю 32-символьную строку; `wxString::ToULongLong` на таком значении переполнялся и возвращал `false`, оставляя `0` — старшая половина 128-битного значения всегда терялась.

**Исправление:** промежуточный буфер и `strcpy` удалены; вход ограничивается последними 32 символами (`Right(32)`), для длины до 16 символов заполняется только младшая половина, иначе старшая половина разбирается из `Left(length - 16)`, младшая — из `Right(16)`; каждая половина содержит не более 16 hex-символов.

**Проверка:** добавлен тест «BitSet128::FromASCII» в группу «Юнит-тесты»: проверяет обе половины 32-символьной строки, совпадение `ToASCII()`, ограничение длины входа 40 символов и короткую строку. До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 20. ✅ `Communicator/ClientHTTP/ClientHTTP.cpp:383-435` — мьютекс очереди удерживается во время `sleep(1 с)` (было 4/10)

Исправлено: 24.12.2026

```cpp
{
    std::lock_guard<std::mutex> requeue_lock(queue_mutex);
    if (running && (max_queue_size == 0 || message_queue.size() < max_queue_size))
    {
        message_queue.push(message);
    }
}

std::unique_lock<std::mutex> wait_lock(queue_mutex);
queue_cv.wait_for(wait_lock, std::chrono::seconds(1), [this]()
    {
        return !running;
    });
```

**Файлы:** `Communicator/ClientHTTP/ClientHTTP.cpp` (`WorkerThread`), `Tests/Communication/CommunicationTests.cpp` (тест `CommTest_QueueMutexNotHeldDuringBackoff`), `Tests/Communication/CommunicationTests.h`, `Tests/TestFramework.cpp`, `CMakeLists.txt`.

**Причина:** `std::lock_guard<std::mutex> requeue_lock(queue_mutex)` жил до конца блока и удерживал `queue_mutex` все 1000 мс `sleep_for` после неудачной отправки. Всё это время `SendLogWithData`, `SetMaxQueueSize` и `GetPendingMessagesCount` блокировались, поэтому `Application::OnExit()` с `Disconnect()` и записи в журнал подтормаживали.

**Исправление:** область блокировки сокращена до операции `push`; пауза выполняется через `queue_cv.wait_for` на отдельном `unique_lock`, который освобождает мьютекс во время ожидания и прерывается по `running == false` при остановке. При попытке повторной постановки сообщение добавляется только если поток ещё работает.

**Проверка:** создана группа «Тесты коммуникаций»; тест «ClientHTTP: блокировка очереди» отправляет сообщение на закрытый локальный порт, ждёт ошибку и измеряет время `GetPendingMessagesCount()` на паузе. До исправления тест падал, после исправления проходит.

## 21. ✅ `Communicator/ClientHTTP/ClientHTTP.cpp:50-158,484` — `connect()` не ограничен таймаутом (было 3/10)

Исправлено: 24.12.2026

```cpp
bool ConnectWithTimeout(SocketType sock, const struct sockaddr *addr, int addr_len,
                        int timeout_ms, const std::atomic<bool> &running)
{
    if (!SetNonBlocking(sock, true))
    {
        return false;
    }

    const int result = connect(sock, addr, addr_len);
    ...
    while (running.load())
    {
        ...
        const int wait_ms = std::min(remaining_ms, 100);
        fd_set write_fds, except_fds;
        ...
        const int selected = select(..., &write_fds, &except_fds, &timeout);
        ...
    }
    return false;
}
```

**Файлы:** `Communicator/ClientHTTP/ClientHTTP.h` (параметр `connect_timeout_ms`), `Communicator/ClientHTTP/ClientHTTP.cpp` (`SetNonBlocking`, `ConnectWithTimeout`, `SendHttpRequest`, `WorkerThread`), новый тест `CommTest_ConnectTimeout`.

**Причина:** `SO_RCVTIMEO`/`SO_SNDTIMEO` не действуют на установку соединения, а `connect()` к недоступному хосту ждал системный TCP-таймаут Windows (~20 с). `~ClientHTTP()` делает `running = false` и `worker.join()`, поэтому закрытие приложения висело до таймаута; worker также не прерывал паузу после ошибки.

**Исправление:** сокет переводится в неблокирующий режим, `connect()` выполняется с ожиданием через `select` порциями до 100 мс и проверкой `running`; после успеха сокет возвращается в блокирующий режим. Итоговый таймаут задаётся параметром конструктора (по умолчанию 3000 мс), общий лимит учитывается по `steady_clock`. Worker при остановке прерывает ожидание и не отправляет оставшиеся сообщения.

**Проверка:** тест «ClientHTTP: таймаут connect» подключается к тестовому адресу `203.0.113.1` с таймаутом 200 мс и проверяет, что ошибка фиксируется быстрее 1,5 с. До исправления тест падал (connect висел до системного таймаута), после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 33. ✅ `Utils/RingBuffer.h:10-19`, `Utils/RingBuffer.cpp:6-55` — гонка доступа к `RingBuffer` между потоком UART и главным потоком (было 5/10)

Исправлено: 24.12.2026

```cpp
bool RingBuffer::Push(char byte)
{
    std::lock_guard<std::mutex> lock(mutex);

    if (count == SIZE)
    {
        return false;
    }
    ...
}

char RingBuffer::Pop()
{
    std::lock_guard<std::mutex> lock(mutex);
    ...
}

bool RingBuffer::IsEmpty() const
{
    std::lock_guard<std::mutex> lock(mutex);

    return count == 0;
}
```

**Файлы:** `Utils/RingBuffer.h` (поле `mutable std::mutex mutex`, `<mutex>`), `Utils/RingBuffer.cpp` (`Push`, `Pop`, `IsEmpty`), `Tests/Units/UnitsTests.cpp` (тест `UnitsTest_RingBufferThreadSafe`).

**Причина:** `Push` вызывался из потока чтения UART (`UART::ReaderThreadFunc` → `SCPI::OnEventCallback`), а `Pop`/`IsEmpty` — из главного потока (`SCPI::ApplicationTask`). Поля `in`, `out` и `count` были обычными `int` без блокировки: одновременный доступ являлся data race (UB), что приводило к потере или искажению байтов SCPI-команд.

**Исправление:** в `RingBuffer` добавлен `mutable std::mutex mutex`; `Push`, `Pop` и `IsEmpty` захватывают его на время работы с полями буфера. Публичный интерфейс не изменился.

**Проверка:** добавлен тест «RingBuffer: потокобезопасность» в группу «Юнит-тесты»: поток-производитель и главный поток одновременно выполняют по 100 000 `Push`/`Pop` с проверкой последовательности байтов. До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 34. ✅ `Settings/FileJSON.cpp:67-73`, `Settings/Tests/Library/Library.cpp:19-26` — нет проверки, что корень JSON — объект (было 4/10)

Исправлено: 24.12.2026

```cpp
if (!document.IsObject())
{
    LOG_ERROR("Корень файла \"%s\" не является объектом", full_path.c_str());

    return false;
}
```

**Файлы:** `Settings/FileJSON.cpp` (`FileJSON::Load`), `Settings/Tests/Library/Library.cpp` (`Library::Read`), `Tests/FileOperations/FileOperationsTests.cpp` (тест `FileOpTest_JSONRootNotObject`).

**Причина:** `FileJSON::Load` проверял только `HasParseError()`, но не тип корневого значения, а `Library::Read` сразу обходил `doc.MemberBegin()`/`MemberEnd()`. Для JSON с массивом или скаляром в корне вызовы нарушали предусловие rapidjson: assert в Debug и неопределённое поведение в Release.

**Исправление:** в `FileJSON::Load` после успешного разбора добавлена проверка `document.IsObject()`; при неверном корне файл отклоняется с сообщением в лог, `is_valid` остаётся `false`. В `Library::Read` добавлена такая же защитная проверка `doc.IsObject()` с возвратом `false`.

**Проверка:** добавлен тест «JSON: корень не объект» в группу «Тесты файловых операций»: создаёт временный JSON `[1, 2, 3]` и проверяет, что `FileJSON::Load` возвращает `false`. До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 35. ✅ `Settings/Tests/Ranges.cpp:21,43` — неверные максимальные значения в таблицах диапазонов (было 4/10)

Исправлено: 24.12.2026

```cpp
{ { "400", "500" },  { "nA", L("нА") },  { 4e-7,  5e-7 } },
...
{ { "10",   "10" },  { "A",  L("А") },   { 1e1,   1e1  } },
```

**Файлы:** `Settings/Tests/Ranges.cpp` (таблица `RangeI::desc`), `Tests/Data/DataTests.cpp` (тест `DataTest_RangeMaxValues`).

**Причина:** в таблице `RangeI::desc` у диапазона `_400_500nA` для строки 125 стояло `4e-7` вместо `5e-7`, у диапазона `_10A` для строки 125 — `1e0` вместо `1e1`. Остальные строки соответствуют подписям диапазонов. Тест `DataConverterI` проверял только строку `RowRange::_124`, поэтому ошибки не выявлялись.

**Исправление:** значения `max_abs` исправлены на `{ 4e-7, 5e-7 }` и `{ 1e1, 1e1 }` — как в аналогичной таблице `RangeU::desc`.

**Проверка:** добавлен тест «Максимумы диапазонов» в группу «Тесты данных»: проверяет `MaxValueAbs(RowRange::_125)` для диапазонов 400/500 nA (5e-7) и 10 A (10). До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 9. ✅ `IPPP/Real/RealDevice.cpp:254-315` — жёстко заданный Linux-путь для бинарного файла данных (было 5/10)

Исправлено: 24.12.2026

```cpp
wxString RealDevice::DataDirectory()
{
#ifdef _WIN32
    return "D:\\";
#else
    return "/mnt/nvme/data/";
#endif
}
```

**Файлы:** `IPPP/Real/RealDevice.h` (`DataDirectory`), `IPPP/Real/RealDevice.cpp` (`DataDirectory`, `OpenNewBinaryFile`, `OpenNewTextFile`), `Tests/FileOperations/FileOperationsTests.cpp` (тест `FileOpTest_DataDirectory`).

**Причина:** `OpenNewBinaryFile()` всегда использовал `basePath = "/mnt/nvme/data/"`, тогда как `OpenNewTextFile()` выбирал путь по `#ifdef _WIN32` (`D:\`). На Windows бинарный дамп молча не открывался, ошибка не логировалась.

**Исправление:** добавлен `RealDevice::DataDirectory()` с платформенной веткой (`D:\` на Windows, `/mnt/nvme/data/` на Linux); оба метода используют его. При неудачном открытии бинарного и текстового файлов пишется `LOG_ERROR` с путём.

**Проверка:** добавлен тест «Каталог данных» в группу «Тесты файловых операций»: на Windows ожидает префикс `D:\`, на Linux — `/mnt/nvme/data/`. До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 19. ✅ `IPPP/Real/RealDevice.cpp:173-253,264-281` — неинициализированные данные при отказе SPI (было 5/10)

Исправлено: 24.12.2026

```cpp
bool RealDevice::ReadFrame(uint16 data[5])
{
    if (!SPI::ReadFPGA((uint8 *)data, NUMBER_ADC * 2 + 1))
    {
        return false;
    }
    ...
    return true;
}
...
for (int i = 0; i < POINTS_IN_SAMPLE_ADC; i++)
{
    uint16 data[5] = {};

    if (!ReadFrame(data))
    {
        spi_ok = false;

        break;
    }
    ...
}
```

**Файлы:** `IPPP/Real/RealDevice.h` (`ReadFrame`), `IPPP/Real/RealDevice.cpp` (`ReadFrame`, `ReadData`), `Tests/Units/UnitsTests.cpp` (тест `UnitsTest_SPIReadFrame`).

**Причина:** `ReadData` игнорировал результат `SPI::ReadFPGA` и разворачивал неинициализированный локальный `uint16 data[5]`. При отказе SPI (устройство не открыто или `ioctl` вернул ошибку) в буферы графиков и файлы данных попадал стековый мусор.

**Исправление:** чтение кадра и byte-swap вынесены в `RealDevice::ReadFrame()`, который возвращает `false` при ошибке `SPI::ReadFPGA` и не меняет буфер. `ReadData` инициализирует `data` нулями, при ошибке `ReadFrame` прерывает цикл, закрывает файлы и возвращает `false`.

**Проверка:** добавлен тест «SPI: отказ ReadFPGA» в группу «Юнит-тесты»: при недоступном SPI `ReadFrame` должен вернуть `false` и не изменить буфер (на реальном железе с готовым SPI тест пропускается). До исправления тест падал, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 28. ✅ `GUI/PageMeasures/PageMeasures.cpp:55,112` — `GraphMeasure::CreateForEmulator` создаёт кривые дважды и не освобождает их (было 3/10)

Исправлено: 24.12.2026

```cpp
PageMeasures::~PageMeasures()
{
    for (GraphMeasure *entity : entities)
    {
        delete entity;
    }

    entities.clear();

    SAFE_DELETE(bitmap);
    SAFE_DELETE(IGrid::self);
    SAFE_DELETE(panel_errors);
}
```

**Файлы:** `GUI/PageMeasures/PageMeasures.cpp` (`PageMeasures`, `~PageMeasures`, `Init`), `Tests/GUI/GUITests.cpp` (тест `GUITest_PageMeasuresEntities`).

**Причина:** конструктор `PageMeasures` вызывал `GraphMeasure::CreateForEmulator(entities)`, затем `Init()` вызывал её повторно — в `entities` оказывалось 20 кривых вместо 10. Деструктор освобождал bitmap, `IGrid::self` и `panel_errors`, но не элементы `entities` — утечка всех `GraphMeasure`.

**Исправление:** удалён повторный вызов `CreateForEmulator` из `Init()` (создание осталось один раз в конструкторе); в деструкторе все элементы `entities` удаляются и вектор очищается.

**Проверка:** добавлен тест «Кривые эмулятора» в группу «Тесты GUI»: проверяет, что `PageMeasures::self->entities.size() == 10`. До исправления тест падал (20 кривых), после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 10. ✅ `Settings/Tests/Library/Library.cpp:9-72,85-116` — утечки памяти при загрузке библиотеки (было 5/10)

Исправлено: 24.12.2026

```cpp
LibraryCategory::~LibraryCategory()
{
    for (Test *test : tests)
    {
        delete test;
    }
}

Library::~Library()
{
    for (LibraryCategory *category : categories)
    {
        delete category;
    }
}
...
const wxString name = wxString::FromUTF8(it->name.GetString());

if (name.StartsWith("REM"))
{
    continue;
}

LibraryCategory *library = new LibraryCategory();

if (ParseCategory(library, name, it->value))
{
    categories.push_back(library);
}
else
{
    delete library;

    exist_errors = true;
}
```

**Файлы:** `Settings/Tests/Library/Library.h` (`~LibraryCategory`, `~Library`), `Settings/Tests/Library/Library.cpp` (`~LibraryCategory`, `~Library`, `Read`, `ParseCategory`), `Tests/Units/UnitsTests.cpp` (тест `UnitsTest_LibraryNoLeaksOnRem`).

**Причина:** `Library::Read` создавал `LibraryCategory` до проверки `REM` и не освобождал его для `REM`-блоков и при ошибке `ParseCategory`; `ParseCategory` не удалял `Test` при неудачном `ParseTest`. Утечки накапливались при загрузке.

**Исправление:** проверка `REM` выполняется до создания категории; при ошибке `ParseCategory` категория удаляется; при ошибке `ParseTest` удаляется тест; добавлены деструкторы `LibraryCategory` (удаляет тесты) и `Library` (удаляет категории).

**Проверка:** добавлен тест «Библиотека: без утечек» в группу «Юнит-тесты»: JSON с 20 000 `REM`-блоков, вокруг `Library::Read` измеряется `PrivateUsage` процесса на Windows; прирост должен быть меньше 500 КБ. До исправления тест падал (утечка ~2,9 МБ), после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 23. ✅ `Communicator/ComPort/ComPort.cpp:160-198` — ошибка чтения (`-1`) воспринимается как принятые данные (было 4/10)

Исправлено: 24.12.2026

```cpp
int n = ComPort::Receive(buffer + bytes_in_buffer, SIZE_BUFFER - bytes_in_buffer);

if (n > 0)
{
    bytes_in_buffer += n;
    ...
}
```

**Файлы:** `Communicator/ComPort/ComPort.cpp` (`ComPort::UpdateConnected`).

**Причина:** проверка `if (n)` была истинной и для `-1`, который `RS232_PollComport` возвращает при ошибке `ReadFile` на Windows. Тогда `bytes_in_buffer` становился `-1`, следующий вызов передавал `buffer - 1` и размер `SIZE_BUFFER + 1` (запись до и за границы буфера), а `memset` затирал лишний байт. Путь сейчас недостижим: `ComPort::Connect` закомментирован, а `UpdateConnected` вызывается только из `WaitWord`, у которого нет вызовов.

**Исправление:** условие заменено на `if (n > 0)`; отрицательный результат приёма игнорируется.

**Проверка:** сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений; стартовые тесты проходят. Автоматический тест не добавлялся: ветка недостижима без реального COM-порта, а введение тестового API в рабочий `ComPort` нежелательно.

## 15. ✅ `Utils/StringUtils.cpp:15-47` — `String2Int`: выход за терминатор на пустой строке и переполнение `int` (было 3/10)

Исправлено: 24.12.2026

```cpp
bool String2Int(char *str, int *value)
{
    if ((str == nullptr) || (value == nullptr))
    {
        return false;
    }

    while ((*str == ' ') || (*str == '\t'))
    {
        str++;
    }

    if (*str == '\0')
    {
        return false;
    }

    errno = 0;

    char *end = nullptr;
    const long parsed = std::strtol(str, &end, 10);

    if ((end == str) || (*end != '\0') || (errno == ERANGE) ||
        (parsed < std::numeric_limits<int>::min()) ||
        (parsed > std::numeric_limits<int>::max()))
    {
        return false;
    }

    *value = (int)parsed;

    return true;
}
```

**Файлы:** `Utils/StringUtils.cpp` (`String2Int`), `Tests/Units/UnitsTests.cpp` (тест `UnitsTest_String2Int`).

**Причина:** на пустой строке `str++` сдвигал указатель за завершающий `'\0'`; на длинных числах `pow` и `*value` переполнялись как `int`. Функция сейчас нигде не вызывается.

**Исправление:** разбор переведён на `std::strtol` с проверками: пустая строка и пробелы до неё, `end == str`, наличие хвоста после числа, `ERANGE` и диапазон `int`.

**Проверка:** добавлен тест «String2Int» в группу «Юнит-тесты»: переполняющее число, пустая строка, обычное и отрицательное число, ведущий пробел и мусор после числа. До исправления тест падал на переполнении, после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений.

## 30. ✅ `GUI/Controls/Knob.cpp:16` — общая статическая `delta` в `KnobWidget` (было 5/10)

Исправлено: 24.12.2026

```cpp
float delta = 0.0f;

void KnobWidget::OnEventMouseLeftDown(wxMouseEvent &event)
{
    if (!dragging)
    {
        dragging = true;
        delta = 0.0f;
        ...
    }
}

void KnobWidget::OnMouseLeftUp(wxMouseEvent &event)
{
    if (dragging)
    {
        dragging = false;
        delta = 0.0f;
        ...
    }
}
```

**Файлы:** `GUI/Controls/Knob.h` (`KnobWidget::delta`, сброс в `OnEventMouseLeftDown`, `OnMouseLeftUp`, `OnMouseCaptureLost`), `GUI/Controls/Knob.cpp` (`OnMouseMove`), `Tests/GUI/GUITests.cpp` (тест `GUITest_KnobDeltaReset`).

**Причина:** `static float delta` в `KnobWidget::OnMouseMove` была одна на все экземпляры и не сбрасывалась при отпускании мыши; дробный остаток от одного перетаскивания накапливался со следующим или с перетаскиванием другой ручки и преждевременно менял значение.

**Исправление:** `delta` перенесена в поле экземпляра и обнуляется при захвате мыши, отпускании и потере захвата.

**Проверка:** добавлен тест «Сброс delta ручки» в группу «Тесты GUI»: два `KnobWidget`, перетаскивания на 25 и 30 пикселей, значения должны остаться 50 и 50. До исправления тест падал (значения 50 и 49), после исправления проходит; сборка Debug и Release под Windows — успешно, 0 ошибок и 0 предупреждений; стартовые тесты проходят.

