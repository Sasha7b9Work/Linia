# Баги — Linia2

Дата аудита: 27.11.2026.
Область: `sources/Linia2/src` (C++, wxWidgets, pthreads).
Платформы: Linux / Windows.

**Формат ведения:**
- сквозная нумерация ошибок;
- строка метаданных у каждой ошибки: опасность | файл | дата обнаружения;
- у каждой ошибки — метка Тест: ДА (имя теста) или Тест: НЕТ; ДА ставится только при наличии прямого регресс-теста на баг;
- открытые баги описаны здесь полностью, с предлагаемым исправлением;
- после исправления в этом файле остаются номер, название, дата обнаружения, степень
  опасности и дата фикса, а описание ошибки вместе с описанием исправления
  дописывается в конец [`FIXES.md`](FIXES.md).

Степень опасности: `HIGH` — падение, порча/потеря данных или use-after-free;
`MIDDLE` — функциональная ошибка или несинхронизированный доступ без гарантированного
падения; `LOW` — локальный дефект с узким сценарием или без текущих вызовов.

Документ самодостаточный: новая сессия может работать только с ним, без повторного
анализа исходников. Все ссылки — `путь:строка` относительно `sources/Linia2/src/`.

---

## Контекст

Приложение Linia2-GUI — кроссплатформенное (Linux / Windows), C++, wxWidgets, pthreads.

| Поток | Точка входа | Что делает |
|---|---|---|
| GUI | `MainWindow`, главный поток wxWidgets | интерфейс, настройки, измерения, консоль |
| UART | `UART::ReaderThreadFunc` (`Communicator/UART/UART.cpp:114`), pthread | приём байтов, `recv_callback` → `SCPI::OnEventCallback` |
| ClientHTTP | рабочий поток `ClientHTTP` (`Communicator/ClientHTTP/ClientHTTP.cpp`) | отправка очереди логов и данных |

Главные открытые риски текущей редакции:

- гонка доступа к `RingBuffer` между потоком UART и главным потоком (п. 33);
- ошибки разбора/путей, утечки памяти и латентные дефекты, перечисленные ниже.

---

## Исправленные

| № | Название | Обнаружен | Опасность | Исправлен | Детали | Тест |
|---|---|---|---|---|---|---|
| 1 | `vsprintf` без проверки размера буфера | 27.11.2026 | HIGH | 10.12.2026 | [`FIXES.md`](FIXES.md), запись 1 | НЕТ |
| 2 | `Push` без контроля границ, переполнение буфера приёма | 27.11.2026 | HIGH | 10.12.2026 | [`FIXES.md`](FIXES.md), запись 2 | НЕТ |
| 3 | Результат `FindMember()` разыменовывался без проверки на `MemberEnd()` | 27.11.2026 | HIGH | 10.12.2026 | [`FIXES.md`](FIXES.md), запись 3 | НЕТ |
| 4 | `WaitWord()` зацикливается навсегда, если слово не пришло | 27.11.2026 | HIGH | 10.12.2026 | [`FIXES.md`](FIXES.md), запись 4 | НЕТ |
| 5 | `SplitToWords` копирует строку в стековый буфер без контроля длины | 27.11.2026 | HIGH | 10.12.2026 | [`FIXES.md`](FIXES.md), запись 5 | НЕТ |
| 6 | Динамические данные передаются как строка формата | 27.11.2026 | HIGH | 10.12.2026 | [`FIXES.md`](FIXES.md), запись 6 | НЕТ |
| 8 | Чтение за концом строки при разборе параметров `UPGRADE` | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 8 | ДА (`SCPITest_UpgradeInvalidRejected`) |
| 11 | `BitSet128::FromASCII`: переполнение буфера и всегда нулевая старшая половина | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 11 | ДА (`UnitsTest_BitSet128FromASCII`) |
| 12 | Нет обнаружения переполнения кольцевого буфера | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 12 | ДА (`UnitsTest_RingBufferOverflow`) |
| 17 | Потеря данных при частичной записи в UART | 27.11.2026 | HIGH | 10.12.2026 | [`FIXES.md`](FIXES.md), запись 17 | НЕТ |
| 18 | Обращение к `wxTextCtrl` из рабочего потока | 27.11.2026 | HIGH | 11.12.2026 | [`FIXES.md`](FIXES.md), запись 18 | ДА (`GUITest_AddLineFromThread`) |
| 24 | «Вырезать и вставить» на FTP в том же каталоге удаляет файл | 27.11.2026 | HIGH | 11.12.2026 | [`FIXES.md`](FIXES.md), запись 24 | ДА (`FileOpTest_SameFTPSourceAndDestination`) |
| 25 | Разыменование `OStT::current == nullptr` | 27.11.2026 | HIGH | 11.12.2026 | [`FIXES.md`](FIXES.md), запись 25 | ДА (`GUITest_UnsupportedUGO`) |
| 26 | Undo для MOVE удаляет перемещённые файлы | 27.11.2026 | HIGH | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 26 | ДА (`FileOpTest_UndoMove`) |
| 27 | Повторный `Find('/')` с начала строки ломает разбор FTP-пути | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 27 | ДА (`FileOpTest_FTPPathParsing`) |
| 32 | `SU::GetWord` копирует слово без контроля длины | 27.11.2026 | HIGH | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 32 | ДА (`UnitsTest_GetWordBounds`) |
| 39 | Кириллица в логе и консоли сохранялась в двойной кодировке | 11.12.2026 | MIDDLE | 11.12.2026 | [`FIXES.md`](FIXES.md), запись 39 | НЕТ |

---

## Открытые

### MIDDLE

| № | Название | Файл:строка | Обнаружен | Опасность | Тест |
|---|---|---|---|---|---|
| 7 | Файл лога обнуляется при каждом запуске | `Utils/Log.cpp:45-54` | 27.11.2026 | MIDDLE | НЕТ |
| 9 | Жёстко заданный Linux-путь для бинарного файла данных | `IPPP/Real/RealDevice.cpp:264` | 27.11.2026 | MIDDLE | НЕТ |
| 10 | Утечки памяти при загрузке библиотеки | `Settings/Tests/Library/Library.cpp:23,69` | 27.11.2026 | MIDDLE | НЕТ |
| 19 | Неинициализированные данные при отказе SPI | `IPPP/Real/RealDevice.cpp:220-240` | 27.11.2026 | MIDDLE | НЕТ |
| 20 | Мьютекс очереди удерживается во время `sleep(1 с)` | `Communicator/ClientHTTP/ClientHTTP.cpp:272-280` | 27.11.2026 | MIDDLE | НЕТ |
| 23 | Ошибка чтения (`-1`) воспринимается как принятые данные (латентный) | `Communicator/ComPort/ComPort.cpp:159-196` | 27.11.2026 | MIDDLE | НЕТ |
| 33 | Гонка доступа к `RingBuffer` между потоком UART и главным потоком | `Utils/RingBuffer.h:13-16`; `IPPP/SCPI/SCPI.cpp:52,59` | 27.11.2026 | MIDDLE | НЕТ |
| 34 | Нет проверки, что корень JSON — объект | `Settings/Tests/Library/Library.cpp:17-21` | 27.11.2026 | MIDDLE | НЕТ |
| 35 | Неверные максимальные значения в таблицах диапазонов (латентный) | `Settings/Tests/Ranges.cpp:21,43` | 27.11.2026 | MIDDLE | НЕТ |

#### 7. Файл лога обнуляется при каждом запуске

`Log` вызывает `log_file.Create(file_name)` до проверки `Exists()`. `wxTextFile::Create()`
открывает файл в режиме `wxFile::write` и усекает существующий, поэтому после `Create()`
проверка `Exists()` всегда истинна, ветка `else` недостижима, а лог теряется при каждом
старте. Механика `CutSize()` (`Utils/Log.cpp:233-242`, обрезка до 10000 строк) теряет смысл.

Предлагаемое исправление: вызывать `Create()` только если файла нет; существующий открывать
через `Open()`.

#### 9. Жёстко заданный Linux-путь для бинарного файла данных

`RealDevice::OpenNewBinaryFile()` (`IPPP/Real/RealDevice.cpp:264`) всегда использует
`basePath = "/mnt/nvme/data/"`, тогда как `OpenNewTextFile()` (`:285-289`) выбирает путь по
`#ifdef _WIN32` (`D:\`). На Windows открытие `/mnt/nvme/data/<время>.bin` заведомо не удаётся;
ошибка не логируется, и бинарный дамп данных молча не пишется (текстовый при этом пишется).

Предлагаемое исправление: применить ту же платформенную ветку, что и в `OpenNewTextFile()`,
и логировать ошибку открытия.

#### 10. Утечки памяти при загрузке библиотеки

В `Library.cpp:23` `LibraryCategory *library = new LibraryCategory()` создаётся до проверок и
не освобождается для `REM`-блоков и при ошибке `ParseCategory()`. В `ParseCategory()`
(`:69-80`) `Test *test = new Test{ library }` также не удаляется при неудачном `ParseTest`.
При повторной загрузке библиотеки утечки накапливаются на каждый `REM`, категорию с ошибкой
разбора и некорректный тест.

Предлагаемое исправление: создавать объект после проверки имени или использовать
`std::unique_ptr`/`std::vector<std::unique_ptr<...>>`.

#### 19. Неинициализированные данные при отказе SPI

В `RealDevice.cpp:220-240` результат `SPI::ReadFPGA((uint8 *)data, NUMBER_ADC * 2 + 1)`
игнорируется, а локальный `uint16 data[5]` не инициализирован. `SPI::ReadFPGA`
(`Communicator/SPI/SPI.cpp:170-215`) возвращает `false`, ничего не записав в буфер, если
`/dev/spidev0.0` не открыт (`:178-181`) или не прошёл `ioctl` (`:190`, `:212`). При отказе SPI
в буферы графиков и файлы данных попадает стековый мусор; чтение неинициализированной памяти —
неопределённое поведение.

Предлагаемое исправление: проверять результат `SPI::ReadFPGA` и прерывать итерацию (или
заполнять `data` нулями перед вызовом).

#### 20. Мьютекс очереди удерживается во время `sleep(1 с)`

В `ClientHTTP.cpp:272-280` `std::lock_guard<std::mutex> requeue_lock(queue_mutex)` живёт до
конца блока, то есть все 1000 мс паузы `sleep_for(seconds(1))` после неудачной отправки. Всё
это время `SendLogWithData`, `SetMaxQueueSize` и `GetPendingMessagesCount` блокируются на
`queue_mutex`. Через `SendLogWithData` из GUI-потока проходят `Connect()`/`Disconnect()`
(`Application.cpp:222`, `:330`), поэтому при недоступном сервере старт, выход и записи в журнал
подтормаживают до секунды на каждую неудачную отправку.

Предлагаемое исправление: сократить область блокировки до операции `push` и спать уже после
освобождения мьютекса.

#### 23. Ошибка чтения (`-1`) воспринимается как принятые данные (латентный)

В `ComPort.cpp:159-196` `int n = ComPort::Receive(...)`; проверка `if (n)` истинна и для `-1`.
`RS232_PollComport` на Windows возвращает `-1` при ошибке `ReadFile`
(`Communicator/ComPort/rs232.cpp:738-740`): `bytes_in_buffer` становится `-1`, следующий вызов
передаёт `buffer - 1` с размером `SIZE_BUFFER + 1` — запись до начала и за конец статического
буфера, а `std::memset(..., (uint)(SIZE_BUFFER - bytes_in_buffer))` (`:196`) затирает на байт
больше. Сейчас недостижимо: `ComPort::Connect` закомментирован (`Application.cpp:172`), а
`UpdateConnected` вызывается только из `WaitWord`, у которого нет вызовов.

Предлагаемое исправление: `if (n > 0)` вместо `if (n)`.

#### 33. Гонка доступа между потоком UART и главным потоком

`RingBuffer` (`Utils/RingBuffer.h:13-16`) не потокобезопасен: `Push` выполняется в потоке
чтения UART (`UART::ReaderThreadFunc` → `recv_callback` → `SCPI::OnEventCallback`,
`SCPI.cpp:35-53`, поток создаётся в `Communicator/UART/UART.cpp:114`), а `Pop`/`IsEmpty` — в
главном потоке (`RealDevice::ApplicationTask` → `SCPI::ApplicationTask`, `SCPI.cpp:57-62`).
Поля `in`/`out` — обычные `int` без атомарности и блокировки: одновременный доступ — data race
(UB). Помимо перезаписи непрочитанных данных из п. 12 возможны потерянные или задвоенные байты
и разбор мусора вместо SCPI-команд.

Предлагаемое исправление: сделать `in`/`out` атомарными (с ослабленным порядком) либо
защитить `Push`/`Pop` мьютексом, заодно решив вопрос переполнения.

#### 34. Нет проверки, что корень JSON — объект

`Library.cpp:17-21` обходит корень документа через `doc.MemberBegin()/MemberEnd()` без
проверки типа. `FileJSON::Load` (`Settings/FileJSON.cpp:52-65`) проверяет только
`HasParseError()`, но не тип корневого значения. Если `library_std.json` содержит в корне
массив или скаляр, вызовы `MemberBegin()`/`MemberEnd()` у не-объекта нарушают предусловие
rapidjson: assert в Debug-сборке, неопределённое поведение в Release. Файл внешний и
редактируется вручную.

Предлагаемое исправление: перед обходом проверять `doc.IsObject()` и при неверном корне
логировать ошибку и возвращать `false`.

#### 35. Неверные максимальные значения в таблицах диапазонов (латентный)

В `Settings/Tests/Ranges.cpp:21` строка `{ { "400", "500" }, { "nA", "нА" }, { 4e-7, 4e-7 } }`
должна иметь `max_abs` = `5e-7`; в `:43` строка `{ { "10", "10" }, { "A", "А" },
{ 1e1, 1e0 } }` должна иметь `max_abs` = `1e1`. В остальных строках таблиц `max_abs`
совпадает с подписью диапазона. Ошибки дают расхождение в 10 раз для диапазона 10 A
(1 A вместо 10 A) и на 20 % для 400/500 nA. Сейчас `RangeI`/`RangeU` используются только в
`SoftTests/DataTests.cpp`, поэтому на измерения не влияют; проявятся при подключении
конвертеров `DataConverterI/U`.

Предлагаемое исправление: `{ 4e-7, 5e-7 }` и `{ 1e1, 1e1 }`.

---

## Открытые мелочи (LOW)

| № | Файл:строка | Суть | Обнаружен | Опасность | Тест |
|---|---|---|---|---|---|
| 13 | `Utils/GlobalFunctions.cpp:296` | `interfaces[0]` без проверки на пустоту; при успешном `GetAdaptersAddresses` с пустым списком — UB, проверять `!interfaces.empty()` и возвращать `""` | 27.11.2026 | LOW | НЕТ |
| 14 | `Communicator/ComPort/ComPort.cpp:177`; `Utils/Log.cpp:141,160` | разыменование `ConsoleRS232::self` без проверки (приём до создания/после закрытия консоли); добавить проверку как в `Log::Write()` | 27.11.2026 | LOW | НЕТ |
| 15 | `Utils/StringUtils.cpp:12-45` | `String2Int`: на пустой строке `str++` уводит за `'\0'`, на длинных числах переполняет `int` (UB); проверять `*str` до сдвига и ограничить длину | 27.11.2026 | LOW | НЕТ |
| 16 | `Utils/String.cpp:191-201` | `operator[]` при `i < 0` возвращает `buffer[i]` до начала буфера; условие `i < 0 || Size() < i` | 27.11.2026 | LOW | НЕТ |
| 21 | `Communicator/ClientHTTP/ClientHTTP.cpp:320-332` | `connect()` не ограничен таймаутом (`SO_RCVTIMEO`/`SO_SNDTIMEO` не действуют на установку), поток висит до системного таймаута, деструктор блокируется в `join()` | 27.11.2026 | LOW | НЕТ |
| 22 | `IPPP/SCPI/SCPI.cpp:167` | `memmove` копирует на 2 байта больше (`pointer - pos + 1` вместо `pointer - pos - 1`), возможный выход за границу; исправить длину и убрать `//-V201` | 27.11.2026 | LOW | НЕТ |
| 28 | `GUI/PageMeasures/PageMeasures.cpp:55,112` | `GraphMeasure::CreateForEmulator` вызывается дважды (20 кривых вместо 10), элементы `entities` не освобождаются в деструкторе | 27.11.2026 | LOW | НЕТ |
| 29 | `GUI/Controls/ControlDataFPGA.cpp:106-110` | при авто-масштабе постоянного сигнала `max_value == min_value` — деление на ноль, `NaN` и UB при приведении к `int` | 27.11.2026 | LOW | НЕТ |
| 30 | `GUI/Controls/Knob.cpp:16` | `static float delta` одна на все `KnobWidget` и не сбрасывается; хранить в поле экземпляра и обнулять при захвате/отпускании | 27.11.2026 | LOW | НЕТ |
| 31 | `GUI/PageDebug/Notebook/Register.cpp:647,659` | `1 << i` при `i == 31` — сдвиг в знаковый бит (UB); реально используется 32 разряда, нужно `1u << i` | 27.11.2026 | LOW | НЕТ |
| 36 | `MainWindow.cpp:142,158,166-167` | результаты `Config::ReadString`/`ReadInt`/`Read` не присваиваются, настройки шрифта из конфигурации не применяются | 27.11.2026 | LOW | НЕТ |
| 37 | `Application.cpp:251,315-319` | результат `IDevice::Init()` игнорируется, работа идёт с неинициализированным устройством; `IDevice::impl` обнуляется без `delete` | 27.11.2026 | LOW | НЕТ |
| 38 | `Settings/Color.h:10` | `brightness << 24` переполняет `int` (UB); конструктор с явным `brightness` сейчас не вызывается, нужно `((uint)brightness << 24)` | 27.11.2026 | LOW | НЕТ |

---

## Порядок исправления

1. MIDDLE: 7, 9, 10, 19, 20, 23, 33, 34, 35.
2. Открытые мелочи (LOW): 13, 14, 15, 16, 21, 22, 28, 29, 30, 31, 36, 37, 38.

---

## Карта файлов, где искать

```
Application.cpp                     точка входа, IDevice::Init/DeInit
MainWindow.cpp                      настройки шрифта, главное окно
defines.cpp                         BitSet128::FromASCII
Communicator/ComPort/ComPort.cpp    приём/передача, статический буфер, неверный n = -1
Communicator/ClientHTTP/ClientHTTP.cpp очередь отправки, connect() без таймаута
Communicator/UART/UART.cpp          поток чтения UART
Communicator/SPI/SPI.cpp            SPI::ReadFPGA, отказ устройства
IPPP/Real/RealDevice.cpp            SPI, пути бинарных/текстовых дампов
IPPP/SCPI/HeadSCPI.cpp              разбор команд UPGRADE/HEAD/CONTENT/END
IPPP/SCPI/SCPI.cpp                  RingBuffer, разбор SCPI-команд
GUI/Controls/ControlDataFPGA.cpp    авто-масштаб графика
GUI/Controls/Knob.cpp               общая статическая delta
GUI/PageDebug/Notebook/Register.cpp побитовые сдвиги регистров
GUI/PageMeasures/PageMeasures.cpp   кривые эмулятора
GUI/PageSettings/MyComputer/FilePanelOperations.cpp Undo для MOVE
GUI/PageSettings/MyComputer/FilePanelController.cpp разбор FTP-пути
Settings/Color.h                    упаковка цвета
Settings/Tests/Library/Library.cpp  загрузка библиотеки, утечки, корень JSON
Settings/Tests/Ranges.cpp           таблицы диапазонов
Utils/GlobalFunctions.cpp           интерфейсы сети
Utils/Log.cpp                       файл лога, ConsoleRS232::self
Utils/RingBuffer.cpp                кольцевой буфер
Utils/RingBuffer.h                  кольцевой буфер, in/out
Utils/String.cpp                    String::operator[], String::GetWord
Utils/StringUtils.cpp               SU::GetWord, String2Int
Windows/ConsoleRS232.cpp            консоль, GetWord из ввода пользователя
```

