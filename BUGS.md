# Аудит багов — Linia2

Дата аудита: 27.11.2026
Область: `sources/Linia2/src/` (C++, wxWidgets, pthreads)
Платформы: Linux / Windows

Документ самодостаточный: новая сессия может работать только с ним, без повторного
анализа исходников. Все ссылки — `путь:строка` относительно `sources/Linia2/src/`.

---

## Существенные (6-8/10)

### 2. 🔴 `IPPP/SCPI/SCPI.cpp:75-78` — `Push` без контроля границ, переполнение буфера приёма (8/10)

```cpp
void SCPI::BufferSCPI::Push(uint8 byte)
{
    buffer[pointer++] = byte;   // buffer[SIZE=1024], проверки pointer нет
}
```

**Файлы:** `IPPP/SCPI/SCPI.cpp:75-78` (`Push`), `:103-126` (`ExistMessage`), `:129-132` (`GetMessage`).

Байты из `RingBuffer` перекладываются в `buffer` в `SCPI::ApplicationTask()` (`:57-62`) по одному, без проверки, что `pointer < SIZE`. В `ExistMessage()` буфер очищается (`Clear()`), только если в нём нет символа `':'`; если устройство прислало двоеточие, но не прислало `'\0'`, данные накапливаются и после 1024 байт `Push` пишет за пределы массива `buffer` — порча соседних полей объекта.

Дополнительно `GetMessage()` (`:131`) возвращает `(pchar)buffer` без гарантии нуль-терминатора, а `SCPI::ApplicationTask(message, head)` (`:173-209`) вызывает для него `std::strlen` — чтение за концом принятых данных.

**Исправление:** проверять `pointer < SIZE` в `Push` (при переполнении отбрасывать/сбрасывать буфер) и завершать сообщение нулём перед разбором.

---

### 3. 🔴 `Settings/FileJSON.cpp:145,187,212` — результат `FindMember()` разыменовывается без проверки на `MemberEnd()` (7/10)

```cpp
rapidjson::Value::ConstMemberIterator it = document.FindMember(key1);

if (it->value.GetType() == rapidjson::Type::kObjectType)   // it может быть MemberEnd()
```

**Файлы:** `Settings/FileJSON.cpp:145-147` (`GetIntValue(key1, key2)`), `:187-189` (`GetStringValue(key1, key2)`), `:212-218` (`GetStringValue(key1, key2, key3)`; там же на `:216` не проверяется результат `FindMember(key2)`).

В отличие от одноуровневых версий (`:85`, `:170`), где есть сравнение с `document.MemberEnd()`, здесь разыменование идёт сразу. Если в JSON-файле нет ключа `key1` (или `key2`), итератор указывает за последний элемент, и чтение `it->value` выходит за пределы массива — неопределённое поведение, вплоть до падения при загрузке конфигурации.

**Исправление:** во всех ветках проверять `it != document.MemberEnd()` (а для вложенного — `it != it->value.MemberEnd()`) до обращения к `it->value`.

---

### 4. 🔴 `Communicator/ComPort/ComPort.cpp:250-258` — `WaitWord()` зацикливается навсегда, если слово не пришло (7/10)

```cpp
while (lastAnswer.GetWord(num_word, " ") != word)
{
    UpdateConnected();
}
```

`lastAnswer` обновляется только при приёме данных (`:171`). Если устройство не отвечает, отключено или ответ не содержит ожидаемого слова, цикл не завершается: `UpdateConnected()` при `IsConnected() == false` сразу выходит (`:145-147`), `lastAnswer` не меняется — вечный холостой цикл в потоке GUI (приложение «зависает»).

**Исправление:** ограничить ожидание таймером и прерывать цикл при разрыве соединения.

---

### 5. 🔴 `Utils/StringUtils.cpp:110-116` — `SplitToWords` копирует строку в стековый буфер без контроля длины (7/10)

```cpp
void SU::SplitToWords(const wxString &str, Words &words, pchar delimiters)
{
    words.Clear();

    char buf[1024];

    std::strcpy(buf, str.c_str());
```

Длина `str` не проверяется: строка длиннее 1023 байт переполняет стек. Вызывается, в частности, из `Settings/FileJSON.cpp:104` (`GetVector3`) со значением из внешнего JSON-файла, то есть переполнение достижимо через содержимое файла.

**Исправление:** ограничить копию (`wxStrncat`/`std::strncpy` с `sizeof(buf) - 1` и явным терминатором) либо использовать `wxStringTokenizer` без промежуточного `char`-буфера.

---

### 6. 🔴 `Utils/Log.cpp:139,158,177,211`, `Windows/ConsoleRS232.cpp:81` — динамические данные передаются как строка формата (6/10)

```cpp
String text_string(wxString::Format("Log %3d : %s:%3d : %s : %s", ..., message).c_str());
```

```cpp
String command(line->GetLineText(0).c_str());
```

Конструктор `String(pchar format, ...)` (`Utils/String.h:13`) трактует аргумент как формат для `vsnprintf`. Сюда попадают: сообщение из `wxString::Format`, содержащее лог-сообщение/данные устройства, и строка, введённая пользователем в консоль. Любой символ `%` в этих данных (например, `100%` или `%s`) превращается в спецификацию формата без соответствующих аргументов — неопределённое поведение, чтение мусора со стека, возможное падение.

**Исправление:** передавать данные как аргумент: `String("%s", text)` или использовать `String::Set()`.

---

### 17. 🔴 `Communicator/UART/UART.cpp:193-204` — потеря данных при частичной записи в UART (6/10)

```cpp
int n = write(fd, buffer, size);

if (n < 0)
{
    if (errno == EAGAIN || errno == EWOULDBLOCK)
    {
        LOG_ERROR("Failed to send buffer, errno: %d", errno);
        return false;
    }
}

return (n == size);
```

Порт открыт в неблокирующем режиме (`O_NDELAY`, `:89`). Для tty возможна короткая запись `0 < n < size`: остаток не дописывается, функция просто возвращает `false`. Результат `SendBuffer` игнорируется в `IPPP/Real/RealDevice.cpp:103` (`SendCommand`) и `:113` (`SendBinaryData`). Следствие — обрезанные команды и частично переданный блок прошивки (несовпадение CRC в `PageSTM32`, повторный запуск обновления).

**Исправление:** дописывать остаток в цикле, при `EAGAIN` ждать готовности через `poll`/`select`, а вызывающим проверять результат.

---

### 18. 🔴 `Windows/ConsoleRS232.cpp:142-150` — обращение к `wxTextCtrl` из рабочего потока (6/10)

```cpp
void ConsoleRS232::AddLine(const wxString &str)
{
    mutex.lock();

    text->WriteText(str);
    text->WriteText(L("\n"));

    mutex.unlock();
}
```

`AddLine` вызывается из потока чтения UART: `Communicator/UART/UART.cpp:114` создаёт `pthread`, `:369`/`:378` логируют ошибки `read`/`select`, `Log::Error` (`Utils/Log.cpp:141`) без проверки вызывает `ConsoleRS232::self->AddLine(...)`. Вызовы GUI в wxWidgets допустимы только из главного потока; мьютекс сериализует вызовы между потоками, но не переносит их в GUI-поток — возможны assert, порча внутренних структур и падение.

**Исправление:** передавать строку в GUI-поток через `wxTheApp->CallAfter(...)` (или `wxQueueEvent`), не трогая контролы из чужого потока.

---

### 24. 🔴 `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:293-323` — «вырезать и вставить» на FTP в том же каталоге удаляет файл (7/10)

```cpp
wxString remoteSrc = filename;
wxString remoteDest = filename;

if (srcFTP->DownloadFile(remoteSrc, tempFile))
{
    if (destFTP->UploadFile(tempFile, remoteDest))
    {
        success = true;

        if (data.isCut)
        {
            srcFTP->DeleteFile(remoteSrc);
        }
    }
}
```

Оба пути — просто `filename`, разрешаемый от текущего каталога соответствующего контроллера (`FTPController::BuildFullPath`, `FTPController.cpp:301-312`), причём `data.sourcePath` не используется вовсе. `UploadFile` открывает удалённый файл с `O_TRUNC` (`FTPController.cpp:514-516`). Если источник и приёмник — один сервер и один каталог (обе панели подключены к нему), файл сначала скачивается во временный, затем загружается обратно на тот же путь с усечением, после чего при `isCut` удаляется — данные безвозвратно теряются. Аналогично, если после «вырезать» перейти в другой каталог, `remoteSrc` будет указывать на одноимённый файл уже в нём: он скачается и удалится вместо исходного.

**Исправление:** строить удалённый путь от `data.sourcePath` и сравнивать хост и каталог источника и приёмника; при совпадении операцию отменять.

---

### 25. 🔴 `GUI/PageTests/PanelViewTest.cpp:74-80`, `GUI/PageTests/MeasurersSourcers.cpp:45` — разыменование `OStT::current == nullptr` (6/10)

```cpp
OStT::current = CreateOStT();   // может вернуть nullptr

com_controls.Show();

spec_controls.Tune();

meas_sourcers.Tune();           // MeasurersSourcers::Tune: OStT::current->GetPoint_B(point)
```

`CreateOStT` (`PanelViewTest.cpp:206-251`) возвращает `nullptr` для типа, не входящего в BJT/BJTS/FET/FETS/DARL/THYR/DIOD/ZENER/RES/CAP, и только логирует «Incorrect type OStT». `MeasurersSourcers::Tune` (`MeasurersSourcers.cpp:45`, `:51`), `PanelViewTest::OnEventPaint` (`PanelViewTest.cpp:127`, `:202`) и обработчики `SpecificControls.cpp:27-80` вызывают методы `OStT::current` без проверки. Категория с незнакомым UGO попадает в список тестов (`Library::ParseCategory` принимает любое имя), и её выбор валит приложение.

**Исправление:** после `CreateOStT()` проверять `nullptr` и не вызывать `Tune`/`Draw`/контролы; тесты с неподдерживаемым типом не показывать.

---

### 26. 🔴 `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:607-632` — Undo для MOVE удаляет перемещённые файлы (6/10)

```cpp
case OperationType::COPY:
case OperationType::MOVE:
{
    for (const wxString &filename : op.files)
    {
        wxString fullPath = op.destPath + wxFileName::GetPathSeparator() + filename;

        if (wxDirExists(fullPath))
        {
            FileOperations::DeleteDirectory(fullPath, panel);
        }
        else if (wxFileExists(fullPath))
        {
            wxRemoveFile(fullPath);
        }
    }

    if (op.type == OperationType::MOVE)
    {
        panel->UpdateStatus("Отмена перемещения (частично реализовано)");
    }
```

Для MOVE отмена только удаляет файлы из `destPath` и ничего не возвращает в `sourcePath`, хотя при вставке источник уже удалён (`MoveFile`/`MoveDirectory`, `:135-141`). Сценарий: переместить файл, нажать Ctrl+Z — файл исчезает из нового места и отсутствует в старом, то есть теряется безвозвратно.

**Исправление:** для MOVE выполнять обратный перенос `destPath → sourcePath`; до реализации не регистрировать MOVE как отменяемую операцию.

---

### 32. 🔴 `Utils/StringUtils.cpp:85-99`, `Utils/String.cpp:204-209` — `SU::GetWord` копирует слово без контроля длины (6/10)

```cpp
char *SU::GetWord(pchar data, int num, char out[32], pchar delimit)
{
    Words words(data, delimit);

    if (num <= words.Size())
    {
        std::strcpy(out, words.At(num - 1).c_str());
    }
```

`String::GetWord` (`Utils/String.cpp:204-209`) передаёт сюда `char out[1024]`, но размер буфера в функцию не передаётся, а `strcpy` ничем не ограничен: слово длиннее 1023 байт переполняет стек. Ввод достижим из консоли — `Windows/ConsoleRS232.cpp:90` вызывает `command.GetWord(1, " \0")` для строки, введённой или вставленной пользователем. Кроме того, при `num == 0` условие `0 <= Size()` истинно, и `Words::At(-1)` (`Utils/StringUtils.cpp:240-249`) выполняет `words[(uint)-1]` — чтение вне массива (сейчас таких вызовов нет).

**Исправление:** передавать размер буфера в `SU::GetWord` и копировать через `strncpy`/`snprintf` с ограничением; проверять `num >= 1`.

---

## Средние (4-5/10)

### 7. 🟠 `Utils/Log.cpp:45-54` — файл лога обнуляется при каждом запуске (5/10)

```cpp
log_file.Create(file_name);          // wxTextFile::Create создаёт/усекает файл

if (wxFile::Exists(file_name))       // после Create() всегда true
{
    log_file.Open(file_name);        // открывается уже пустой файл
}
else
{
    log_file.Create(file_name);      // недостижимая ветка
}
```

`wxTextFile::Create()` открывает файл в режиме `wxFile::write` и усекает существующий. Проверка `Exists()` выполняется уже после `Create()`, поэтому лог теряется при каждом старте, а механика `CutSize()` (`:233-242`, обрезка до 10000 строк) теряет смысл.

**Исправление:** вызывать `Create()` только если файла нет; существующий открывать через `Open()`.

---

### 8. 🟠 `IPPP/SCPI/HeadSCPI.cpp:90-105` — чтение за концом строки при разборе параметров `UPGRADE` (5/10)

```cpp
int num_block = (int)std::strtoul(command, &pos, 10);
int size = (int)std::strtoul(pos + 1, &pos, 10);
uint crc32 = std::strtoul(pos + 1, &pos, 16);
```

Если команда заканчивается сразу после числа (`HEAD 1`), `pos` указывает на завершающий `'\0'`, и `pos + 1` читает байт за пределами строки. Аналогично для `CONTENT` (`:97-99`) и `END` (`:104-105`). Значения `size`/`crc32` при этом никак не валидируются и передаются в `PageSTM32` (`:93`, `:100`, `:106`).

**Исправление:** после `strtoul` проверять, что `*pos == ' '`, и разбирать следующее поле только при наличии данных; проверять успешность разбора.

---

### 9. 🟠 `IPPP/Real/RealDevice.cpp:264` — жёстко заданный Linux-путь для бинарного файла данных (5/10)

```cpp
void RealDevice::OpenNewBinaryFile()
{
    ...
    wxString basePath = "/mnt/nvme/data/";
```

В `OpenNewTextFile()` (`:285-289`) путь выбирается по `#ifdef _WIN32` (`D:\`), а в `OpenNewBinaryFile()` — нет. На Windows открытие `/mnt/nvme/data/<время>.bin` заведомо не удаётся; ошибка не логируется, и бинарный дамп данных молча не пишется (текстовый при этом пишется).

**Исправление:** применить ту же платформенную ветку, что и в `OpenNewTextFile()`, и логировать ошибку открытия.

---

### 10. 🟠 `Settings/Tests/Library/Library.cpp:23,69` — утечки памяти при загрузке библиотеки (5/10)

```cpp
LibraryCategory *library = new LibraryCategory();

if (!wxString(it->name.GetString()).StartsWith("REM"))
{
    if (ParseCategory(library, it->name.GetString(), it->value))
    {
        categories.push_back(library);
    }
    else
    {
        exist_errors = true;    // library не освобождается
    }
}
                            // ветка REM: library не освобождается
```

**Файлы:** `Settings/Tests/Library/Library.cpp:23-35` (`Read`), `:69-80` (`ParseCategory`, `Test *test = new Test{ library };` не удаляется при неудачном `ParseTest`).

Объекты создаются до проверок и не освобождаются на всех ветках ошибки: утечка на каждый `REM`-блок, на каждую категорию с ошибкой разбора и на каждый некорректный тест. При повторной загрузке библиотеки утечки накапливаются.

**Исправление:** создавать объект после проверки имени или использовать `std::unique_ptr`/`std::vector<std::unique_ptr<...>>`.

---

### 11. 🟠 `defines.cpp:20-42` — `BitSet128::FromASCII`: переполнение 128-байтного буфера и всегда нулевая старшая половина (4/10)

```cpp
char str_value[128];
std::strcpy(str_value, input.c_str());          // длина input не ограничена

char *end = str_value + std::strlen(str_value);

word64[0] = SU::UInt64FromHex(end - 16);
//        end -= 15;
*end = '\0';                                    // no-op: пишет тот же терминатор

word64[1] = SU::UInt64FromHex(str_value);       // разбирается вся строка, а не первые 16 символов
```

Два дефекта: (1) при `input` длиннее 127 символов `strcpy` переполняет стековый буфер; (2) `*end = '\0'` ничего не меняет, поэтому `word64[1]` вычисляется из всей 32-символьной строки, а `wxString::ToULongLong` на таком значении завершается переполнением и возвращает `false`, оставляя результат `0` — старшая половина 128-битного значения всегда теряется. Судя по закомментированной строке `end -= 15;`, именно отсечение старшей части и задумывалось.

**Исправление:** ограничить длину входа и разбирать первые 16 символов (например, `SU::UInt64FromHex(input.Left(16))`). Метод сейчас нигде не вызывается — дефект потенциальный.

---

### 12. 🟠 `Utils/RingBuffer.cpp:6-33` — нет обнаружения переполнения кольцевого буфера (4/10)

```cpp
void RingBuffer::Push(char byte)
{
    buffer[in] = byte;

    if (++in == SIZE)
    {
        in = 0;
    }
}
```

**Файлы:** `Utils/RingBuffer.cpp:6-33`, `Utils/RingBuffer.h:13-16`; используется в `IPPP/SCPI/SCPI.cpp:9`.

Состояние «полон» неотличимо от «пуст» (`in == out`): когда писатель обгоняет читателя на 1024 байта, `Push` молча затирает непрочитанные данные, а `IsEmpty()` при этом сообщает, что буфер пуст, и `SCPI::ApplicationTask` перестаёт вычитывать данные. Возможна потеря принятых команд от устройства при задержке обработки.

**Исправление:** хранить счётчик заполнения (или отдельный флаг) и возвращать признак переполнения из `Push`.

---

### 19. 🟠 `IPPP/Real/RealDevice.cpp:220-240` — неинициализированные данные при отказе SPI (5/10)

```cpp
uint16 data[5];

SPI::ReadFPGA((uint8 *)data, NUMBER_ADC * 2 + 1);   // результат не проверяется
...
data_dac[num_dac][i] = *pointer;
data_code[i] = (uint8)data[4];
```

`SPI::ReadFPGA` (`Communicator/SPI/SPI.cpp:170-215`) возвращает `false`, ничего не записав в буфер, если `/dev/spidev0.0` не открыт (`:178-181`) или не прошёл `ioctl` (`:190`, `:212`). Результат здесь игнорируется, а `data` не инициализирован: при отказе SPI в буферы графиков и в файлы данных попадает стековый мусор; чтение неинициализированной памяти — неопределённое поведение.

**Исправление:** проверять результат `SPI::ReadFPGA` и прерывать итерацию (или заполнять `data` нулями перед вызовом).

---

### 20. 🟠 `Communicator/ClientHTTP/ClientHTTP.cpp:272-280` — мьютекс очереди удерживается во время `sleep(1 с)` (4/10)

```cpp
std::lock_guard<std::mutex> requeue_lock(queue_mutex);

if (max_queue_size == 0 || message_queue.size() < max_queue_size)
{
    message_queue.push(message);
}

std::this_thread::sleep_for(std::chrono::seconds(1));
```

`lock_guard` живёт до конца блока, то есть все 1000 мс паузы после неудачной отправки. Всё это время `SendLogWithData`, `SetMaxQueueSize` и `GetPendingMessagesCount` блокируются на `queue_mutex`. Через `SendLogWithData` из GUI-потока проходят `Connect()`/`Disconnect()` (`Application.cpp:222`, `:330`), поэтому при недоступном сервере старт, выход и записи в журнал подтормаживают до секунды на каждую неудачную отправку.

**Исправление:** сократить область блокировки до операции `push` и спать уже после освобождения мьютекса.

---

### 23. 🟠 `Communicator/ComPort/ComPort.cpp:159-196` — ошибка чтения (`-1`) воспринимается как принятые данные (латентный) (4/10)

```cpp
int n = ComPort::Receive(buffer + bytes_in_buffer, SIZE_BUFFER - bytes_in_buffer);

if (n)
{
    bytes_in_buffer += n;
```

`RS232_PollComport` на Windows возвращает `-1` при ошибке `ReadFile` (`Communicator/ComPort/rs232.cpp:738-740`). Условие `if (n)` истинно и для `-1`: `bytes_in_buffer` становится `-1`, следующий вызов передаёт `buffer - 1` с размером `SIZE_BUFFER + 1` — запись до начала и за конец статического буфера, а `std::memset(..., (uint)(SIZE_BUFFER - bytes_in_buffer))` (`:196`) затирает на байт больше.

Сейчас недостижимо: `ComPort::Connect` закомментирован (`Application.cpp:172`), а `UpdateConnected` вызывается только из `WaitWord`, у которого нет вызовов.

**Исправление:** `if (n > 0)` вместо `if (n)`.

---

### 27. 🟠 `GUI/PageSettings/MyComputer/FilePanelController.cpp:166-174`, `:397-405` — повторный `Find('/')` с начала строки ломает разбор FTP-пути (4/10)

```cpp
int slashPos = ftpPath.Find('/', false);            // Пропускаем "ftp://"
if (slashPos != wxNOT_FOUND)
{
    slashPos = ftpPath.Find('/', false);     // Находим следующий слэш
    //                    slashPos = ftpPath.Find('/', slashPos + 1);     // Находим следующий слэш
    if (slashPos != wxNOT_FOUND)
    {
        ftpPath = ftpPath.Mid((size_t)slashPos);
    }
```

Оба вызова ищут первый слэш с начала строки, поэтому для `ftp://host/dir` `slashPos` дважды равен 3, и `Mid(3)` даёт `://host/dir`, а не `/dir`. `FTPController::ChangeDirectory` (`FTPController.cpp:326`) отклоняет путь, не начинающийся с `initialPath`, поэтому ввод полного FTP-URL в поле пути не работает. Второй блок (`:397-405`) собран так же: `displayPath = displayPath.Left(pathStart) + newPath` даёт `ftp` + новый путь, и отображаемый путь искажается после навигации.

**Исправление:** в обоих местах искать с позиции найденного слэша: `Find('/', slashPos + 1)` (или `Find("://") + 3`).

---

### 33. 🟠 `Utils/RingBuffer.h:13-16`, `IPPP/SCPI/SCPI.cpp:52,59` — гонка доступа между потоком UART и главным потоком (5/10)

```cpp
char buffer[SIZE];
int in = 0;                 // Сюда ложим очередной байт
int out = 0;                // А отсюда считываем
```

`RingBuffer` не потокобезопасен: `Push` выполняется в потоке чтения UART (`UART::ReaderThreadFunc` → `recv_callback` → `SCPI::OnEventCallback`, `SCPI.cpp:35-53`, поток создаётся в `Communicator/UART/UART.cpp:114`), а `Pop`/`IsEmpty` — в главном потоке (`RealDevice::ApplicationTask` → `SCPI::ApplicationTask`, `SCPI.cpp:57-62`). Поля `in`/`out` — обычные `int` без атомарности и блокировки: одновременный доступ — data race (UB). Помимо перезаписи непрочитанных данных из #12 возможны потерянные или задвоенные байты и разбор мусора вместо SCPI-команд.

**Исправление:** сделать `in`/`out` атомарными (с ослабленным порядком) либо защитить `Push`/`Pop` мьютексом, заодно решив вопрос переполнения.

---

### 34. 🟠 `Settings/Tests/Library/Library.cpp:17-21` — нет проверки, что корень JSON — объект (4/10)

```cpp
const Document &doc = file->Document();

for (auto it = doc.MemberBegin(); it != doc.MemberEnd(); ++it)
```

`FileJSON::Load` (`Settings/FileJSON.cpp:52-65`) проверяет только `HasParseError()`, но не тип корневого значения. Если `library_std.json` содержит в корне массив или скаляр, вызовы `MemberBegin()`/`MemberEnd()` у не-объекта нарушают предусловие rapidjson: assert в Debug-сборке, неопределённое поведение в Release. Файл внешний и редактируется вручную.

**Исправление:** перед обходом проверять `doc.IsObject()` и при неверном корне логировать ошибку и возвращать `false`.

---

### 35. 🟠 `Settings/Tests/Ranges.cpp:21,43` — неверные максимальные значения в таблицах диапазонов (4/10, латентный)

```cpp
{ { "400", "500" },  { "nA", "нА" },  { 4e-7,  4e-7 } },   // строка 21: должно быть 5e-7
...
{ { "10",   "10" },  { "A",  "А" },   { 1e1,   1e0  } },   // строка 43: должно быть 1e1
```

В остальных строках таблиц `max_abs` совпадает с подписью диапазона. Ошибки дают расхождение в 10 раз для диапазона 10 A (1 A вместо 10 A) и на 20 % для 400/500 nA. Сейчас `RangeI`/`RangeU` используются только в `SoftTests/DataTests.cpp`, поэтому на измерения не влияют; проявятся при подключении конвертеров `DataConverterI/U`.

**Исправление:** `{ 4e-7, 5e-7 }` и `{ 1e1, 1e1 }`.

---

## Незначительные (1-3/10)

### 13. 🟡 `Utils/GlobalFunctions.cpp:296` — обращение к `interfaces[0]` без проверки на пустоту (3/10)

```cpp
return wxString(interfaces[0].ipv4);
```

`interfaces` заполняется в цикле по адаптерам; если `GetAdaptersAddresses` вернул успех, но список пуст, обращение к `operator[]` вектора — неопределённое поведение. Кроме того, `wxString` строится из `std::string` (в UTF-8-сборке это безопасно), но берётся IPv4-адрес первого адаптера без проверки, что он непустой.

**Исправление:** проверять `!interfaces.empty()` и возвращать `""`, как в остальных ветках ошибок.

---

### 14. 🟡 `Communicator/ComPort/ComPort.cpp:177` — разыменование `ConsoleRS232::self` без проверки (3/10)

```cpp
ConsoleRS232::self->AddLine(String(_("%s%s"), REVERSE_PROMT, buffer).c_str());
```

**Файлы:** `Communicator/ComPort/ComPort.cpp:177`; тот же паттерн без проверки — `Utils/Log.cpp:141` (`Error`) и `:160` (`ErrorTrace`).

`self` инициализируется в `ConsoleRS232::Create()` (`Windows/ConsoleRS232.cpp:62-76`) и обнуляется в деструкторе. В `Log::Write()` (`Utils/Log.cpp:179`) и `Log::WriteTrace()` (`:213`) вызов защищён проверкой `if (ConsoleRS232::self)`, а в перечисленных местах — нет: приём данных до создания консоли или после её закрытия приведёт к разыменованию `nullptr`.

**Исправление:** добавить такую же проверку, как в `Log::Write()`.

---

### 15. 🟡 `Utils/StringUtils.cpp:12-45` — `String2Int`: выход за терминатор на пустой строке и переполнение `int` (3/10)

```cpp
int sign = str[0] == '-' ? -1 : 1;
if (str[0] < '0' || str[0] > '9')
{
    str++;                                  // на строке "" уводит за '\0'
}
uint64 length = std::strlen(str);
...
    *value += val * pow;
    pow *= 10;                              // переполнение на числах длиннее 9-10 цифр
```

Для пустой строки `str++` сдвигает указатель за завершающий ноль, и `strlen`/`str[i]` читают память за строкой. На длинных числах `pow` и `*value` переполняются как `int` (неопределённое поведение), результат разбора становится произвольным.

**Исправление:** проверять `*str` на `'\0'` до сдвига и ограничивать длину/использовать `std::from_chars` или `std::strtol` с проверкой `errno`.

---

### 16. 🟡 `Utils/String.cpp:191-201` — `operator[]` не отсекает отрицательный индекс (2/10)

```cpp
char &String::operator[](int i) const
{
    static char result = 0;

    if (buffer == nullptr || Size() < i)
    {
        return result;
    }

    return buffer[i];
}
```

При `i < 0` условие `Size() < i` ложно, и возвращается ссылка на `buffer[i]` — чтение/запись до начала буфера. Сейчас класс используется с индексом `0` (`Windows/ConsoleRS232.cpp:85`), но интерфейс допускает отрицательные значения без диагностики.

**Исправление:** условие `i < 0 || Size() < i`.

---

### 21. 🟡 `Communicator/ClientHTTP/ClientHTTP.cpp:320-332` — `connect()` не ограничен таймаутом (3/10)

```cpp
setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, ...);
setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, ...);
...
if (connect(sock, result->ai_addr, (int)result->ai_addrlen) < 0)
```

`SO_RCVTIMEO`/`SO_SNDTIMEO` ограничивают только чтение и запись уже установленного соединения, но не установку. Если хост недоступен (маршрут «в никуда», блокировка пакетов), `connect()` висит до системного таймаута TCP — десятки секунд. Всё это время рабочий поток `ClientHTTP` не обрабатывает очередь, а деструктор (`:31-46`) блокируется в `join()` при выходе из приложения.

**Исправление:** неблокирующий сокет + `poll()`/`select()` с таймаутом на `connect()` (или платформенный `SO_CONNECT_TIME`-аналог).

---

### 22. 🟡 `IPPP/SCPI/SCPI.cpp:167` — `memmove` копирует на 2 байта больше нужного (2/10)

```cpp
std::memmove(buffer, buffer + pos + 1, (size_t)pointer - pos + 1);   //-V201
```

Перемещается остаток строки после терминатора, то есть длина должна быть `pointer - pos - 1`. Текущее выражение читает на 2 байта дальше логических данных; при `pointer`, указывающем на последний допустимый байт, источник уходит за границу массива `buffer`. Предупреждение анализатора подавлено комментарием `//-V201`.

**Исправление:** `(size_t)(pointer - pos - 1)` и убрать подавление.

---

### 28. 🟡 `GUI/PageMeasures/PageMeasures.cpp:55,112` — кривые эмулятора создаются дважды и не освобождаются (3/10)

```cpp
PageMeasures::PageMeasures(...)
{
    ...
    GraphMeasure::CreateForEmulator(entities);   // 10 объектов
    Init();
}

void PageMeasures::Init()
{
    ...
    GraphMeasure::CreateForEmulator(entities);   // ещё 10 объектов
```

`GraphMeasure::CreateForEmulator` (`GUI/PageMeasures/Graphics/GraphMeasure.cpp:52-92`) добавляет 10 новых `GraphMeasure` через `new` и `push_back`, не очищая вектор. Конструктор вызывает её на `:55`, затем `Init()` на `:57` вызывает повторно на `:112` — в `entities` оказывается 20 одинаковых кривых, все они обходятся при отрисовке (`Grid.cpp:224`, `GridNew.cpp:169`). Деструктор (`PageMeasures.cpp:61-66`) освобождает bitmap, `IGrid::self` и `panel_errors`, но элементы `entities` не удаляются — утечка всех объектов.

**Исправление:** создавать кривые один раз (убрать вызов из `Init` или из конструктора) и освобождать элементы `entities` в деструкторе.

---

### 29. 🟡 `GUI/Controls/ControlDataFPGA.cpp:106-110` — деление на ноль при авто-масштабе (3/10)

```cpp
float scale_y = (float)(painter->GetSize().y - 4) / (float)(max_value - min_value);

for (int i = 0; i < painter->GetSize().x; i++)
{
    int y = (int)((float)(data[i] - min_value) * scale_y) + 2;
```

При включённом авто-масштабе (`btnScale`, `:81-97`) границы вычисляются по самим данным. Если сигнал постоянный, все `data[i]` равны, `min_value == max_value`, знаменатель нулевой: `scale_y` становится `inf`, выражение `0 * inf` даёт `NaN`, а преобразование `NaN` во `int` — неопределённое поведение, координаты мусорные.

**Исправление:** при `max_value == min_value` не масштабировать (например, `scale_y = 0`) или расширять диапазон на ±1.

---

### 30. 🟡 `GUI/Controls/Knob.cpp:16` — статическая `delta` общая для всех регуляторов (3/10)

```cpp
static float delta = 0.0f;
```

Локальная статическая переменная одна на все экземпляры `KnobWidget` и на все перетаскивания: в `OnMouseDown`/`OnMouseUp` она не сбрасывается. Накопленный дробный остаток переносится в следующее перетаскивание (первый шаг может оказаться на единицу больше/меньше), а после вращения одного регулятора влияет на поведение другого.

**Исправление:** хранить `delta` полем экземпляра и обнулять при захвате и отпускании мыши.

---

### 31. 🟡 `GUI/PageDebug/Notebook/Register.cpp:647,659` — `1 << i` при `i == 31` (2/10)

```cpp
result |= (1 << i);
...
chboxes[i]->SetValue((new_value & (1 << i)) != 0);
```

`result` и `new_value` — `uint`, но литерал `1` имеет тип `int`; сдвиг единицы в знаковый бит (`i == 31`) — неопределённое поведение. Разрядность 32 реально используется: `REG::_4_ChannelS` (`IPPP/Real/Chips.cpp:81`), регистр создаётся в `PageChannelS.cpp:43`, чекбоксы — `chboxes.resize(32)` (`PainterRegister.cpp:28`), цикл доходит до `i == 31`.

**Исправление:** `1u << i`.

---

### 36. 🟡 `MainWindow.cpp:142,158,166-167` — результаты чтения настроек шрифта отбрасываются (3/10)

```cpp
wxString face_name = "Segoe UI";
Config::ReadString("font_face_name", face_name);

int point_size = 9;
Config::ReadInt("font_point_size", point_size);

Config::Read("font_pixel_size_x", pixel_size.x);
Config::Read("font_pixel_size_y", pixel_size.y);
```

Все эти методы возвращают прочитанное значение и не изменяют аргумент (`Settings/Configurator.cpp:130-169`, объявления в `Configurator.h:22-34`), но результат нигде не присваивается. Поэтому параметры `font_face_name`, `font_point_size`, `font_pixel_size_x/y` из конфигурации никогда не применяются: всегда используются "Segoe UI", 9 и текущий размер шрифта.

**Исправление:** `face_name = Config::ReadString(...)`, `point_size = Config::ReadInt(...)` и т.д.

---

### 37. 🟡 `Application.cpp:251,315-319` — результат `Init()` игнорируется, `IDevice` не освобождается (3/10)

```cpp
IDevice::impl->Init();
...
if (IDevice::impl)
{
    IDevice::impl->DeInit();
    IDevice::impl = nullptr;
}
```

`IDevice::Init()` возвращает `bool` (`IPPP/IDevice.h:18`); `RealDevice::Init()` (`IPPP/Real/RealDevice.cpp:41-62`) возвращает `false`, если не удалось открыть UART. Здесь результат отбрасывается: приложение продолжает работу и вызывает `SendCommand(":INFO")` (`:259`) у неинициализированного устройства, не сообщая об ошибке. В `OnExit` объект, созданный `IDevice::Create()` (`:144`), обнуляется без `delete` — утечка (на выходе из процесса безвредна, но объект освобождается в обход деструктора).

**Исправление:** проверять результат `Init()` и сообщать об ошибке; освобождать `impl` через `delete`.

---

### 38. 🟡 `Settings/Color.h:10` — сдвиг `brightness << 24` переполняет `int` (2/10, латентный)

```cpp
value = b + (uint)(g << 8) + (uint)(r << 16) + (uint)(brightness << 24);
```

`brightness` имеет тип `uint8`, при целочисленном продвижении становится `int`, и `255 << 24` выходит за пределы знакового `int` — неопределённое поведение (на практике даёт `0xFF000000`). Конструктор с явным `brightness` сейчас не вызывается, но значение по умолчанию 255 означает, что любой будущий вызов `Color(r, g, b)` попадёт в этот сдвиг.

**Исправление:** `((uint)brightness << 24)`.

---

