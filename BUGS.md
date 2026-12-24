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
| 9 | Жёстко заданный Linux-путь для бинарного файла данных | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 9 | ДА (`FileOpTest_DataDirectory`) |
| 11 | `BitSet128::FromASCII`: переполнение буфера и всегда нулевая старшая половина | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 11 | ДА (`UnitsTest_BitSet128FromASCII`) |
| 12 | Нет обнаружения переполнения кольцевого буфера | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 12 | ДА (`UnitsTest_RingBufferOverflow`) |
| 17 | Потеря данных при частичной записи в UART | 27.11.2026 | HIGH | 10.12.2026 | [`FIXES.md`](FIXES.md), запись 17 | НЕТ |
| 18 | Обращение к `wxTextCtrl` из рабочего потока | 27.11.2026 | HIGH | 11.12.2026 | [`FIXES.md`](FIXES.md), запись 18 | ДА (`GUITest_AddLineFromThread`) |
| 19 | Неинициализированные данные при отказе SPI | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 19 | ДА (`UnitsTest_SPIReadFrame`) |
| 20 | Мьютекс очереди удерживается во время `sleep(1 с)` | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 20 | ДА (`CommTest_QueueMutexNotHeldDuringBackoff`) |
| 21 | `connect()` не ограничен таймаутом | 27.11.2026 | LOW | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 21 | ДА (`CommTest_ConnectTimeout`) |
| 24 | «Вырезать и вставить» на FTP в том же каталоге удаляет файл | 27.11.2026 | HIGH | 11.12.2026 | [`FIXES.md`](FIXES.md), запись 24 | ДА (`FileOpTest_SameFTPSourceAndDestination`) |
| 25 | Разыменование `OStT::current == nullptr` | 27.11.2026 | HIGH | 11.12.2026 | [`FIXES.md`](FIXES.md), запись 25 | ДА (`GUITest_UnsupportedUGO`) |
| 26 | Undo для MOVE удаляет перемещённые файлы | 27.11.2026 | HIGH | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 26 | ДА (`FileOpTest_UndoMove`) |
| 27 | Повторный `Find('/')` с начала строки ломает разбор FTP-пути | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 27 | ДА (`FileOpTest_FTPPathParsing`) |
| 32 | `SU::GetWord` копирует слово без контроля длины | 27.11.2026 | HIGH | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 32 | ДА (`UnitsTest_GetWordBounds`) |
| 33 | Гонка доступа к `RingBuffer` между потоком UART и главным потоком | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 33 | ДА (`UnitsTest_RingBufferThreadSafe`) |
| 34 | Нет проверки, что корень JSON — объект | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 34 | ДА (`FileOpTest_JSONRootNotObject`) |
| 35 | Неверные максимальные значения в таблицах диапазонов | 27.11.2026 | MIDDLE | 24.12.2026 | [`FIXES.md`](FIXES.md), запись 35 | ДА (`DataTest_RangeMaxValues`) |
| 39 | Кириллица в логе и консоли сохранялась в двойной кодировке | 11.12.2026 | MIDDLE | 11.12.2026 | [`FIXES.md`](FIXES.md), запись 39 | НЕТ |

---

## Открытые

### MIDDLE

| № | Название | Файл:строка | Обнаружен | Опасность | Тест |
|---|---|---|---|---|---|
| 10 | Утечки памяти при загрузке библиотеки | `Settings/Tests/Library/Library.cpp:23,69` | 27.11.2026 | MIDDLE | НЕТ |
| 23 | Ошибка чтения (`-1`) воспринимается как принятые данные (латентный) | `Communicator/ComPort/ComPort.cpp:160-198` | 27.11.2026 | MIDDLE | НЕТ |

#### 10. Утечки памяти при загрузке библиотеки

В `Library.cpp:23` `LibraryCategory *library = new LibraryCategory()` создаётся до проверок и
не освобождается для `REM`-блоков и при ошибке `ParseCategory()`. В `ParseCategory()`
(`:69-80`) `Test *test = new Test{ library }` также не удаляется при неудачном `ParseTest`.
При повторной загрузке библиотеки утечки накапливаются на каждый `REM`, категорию с ошибкой
разбора и некорректный тест.

Предлагаемое исправление: создавать объект после проверки имени или использовать
`std::unique_ptr`/`std::vector<std::unique_ptr<...>>`.

#### 23. Ошибка чтения (`-1`) воспринимается как принятые данные (латентный)

В `ComPort.cpp:160-198` `int n = ComPort::Receive(...)`; проверка `if (n)` истинна и для `-1`.
`RS232_PollComport` на Windows возвращает `-1` при ошибке `ReadFile`
(`Communicator/ComPort/rs232.cpp:738-740`): `bytes_in_buffer` становится `-1`, следующий вызов
передаёт `buffer - 1` с размером `SIZE_BUFFER + 1` — запись до начала и за конец статического
буфера, а `std::memset(..., (uint)(SIZE_BUFFER - bytes_in_buffer))` (`:197`) затирает на байт
больше. Сейчас недостижимо: `ComPort::Connect` закомментирован (`Application.cpp:173`), а
`UpdateConnected` вызывается только из `WaitWord` (`:251-269`), у которого нет вызовов.

Предлагаемое исправление: `if (n > 0)` вместо `if (n)`.

---

## Открытые мелочи (LOW)

| № | Файл:строка | Суть | Обнаружен | Опасность | Тест |
|---|---|---|---|---|---|
| 13 | `Utils/GlobalFunctions.cpp:296` | `interfaces[0]` без проверки на пустоту; при успешном `GetAdaptersAddresses` с пустым списком — UB, проверять `!interfaces.empty()` и возвращать `""` | 27.11.2026 | LOW | НЕТ |
| 14 | `Communicator/ComPort/ComPort.cpp:178`; `Utils/Log.cpp:163,186` | разыменование `ConsoleRS232::self` без проверки (приём до создания/после закрытия консоли); добавить проверку как в `Log::Write()` | 27.11.2026 | LOW | НЕТ |
| 15 | `Utils/StringUtils.cpp:12-45` | `String2Int`: на пустой строке `str++` уводит за `'\0'`, на длинных числах переполняет `int` (UB); проверять `*str` до сдвига и ограничить длину | 27.11.2026 | LOW | НЕТ |
| 16 | `Utils/String.cpp:191-201` | `operator[]` при `i < 0` возвращает `buffer[i]` до начала буфера; условие `i < 0 || Size() < i` | 27.11.2026 | LOW | НЕТ |
| 22 | `IPPP/SCPI/SCPI.cpp:179` | `memmove` копирует на 2 байта больше (`pointer - pos + 1` вместо `pointer - pos - 1`), возможный выход за границу; исправить длину и убрать `//-V201` | 27.11.2026 | LOW | НЕТ |
| 28 | `GUI/PageMeasures/PageMeasures.cpp:55,112` | `GraphMeasure::CreateForEmulator` вызывается дважды (20 кривых вместо 10), элементы `entities` не освобождаются в деструкторе | 27.11.2026 | LOW | НЕТ |
| 29 | `GUI/Controls/ControlDataFPGA.cpp:106-110` | при авто-масштабе постоянного сигнала `max_value == min_value` — деление на ноль, `NaN` и UB при приведении к `int` | 27.11.2026 | LOW | НЕТ |
| 30 | `GUI/Controls/Knob.cpp:16` | `static float delta` одна на все `KnobWidget` и не сбрасывается; хранить в поле экземпляра и обнулять при захвате/отпускании | 27.11.2026 | LOW | НЕТ |
| 31 | `GUI/PageDebug/Notebook/Register.cpp:647,659` | `1 << i` при `i == 31` — сдвиг в знаковый бит (UB); реально используется 32 разряда, нужно `1u << i` | 27.11.2026 | LOW | НЕТ |
| 36 | `MainWindow.cpp:141,157,165-166` | результаты `Config::ReadString`/`ReadInt`/`Read` не присваиваются, настройки шрифта из конфигурации не применяются | 27.11.2026 | LOW | НЕТ |
| 37 | `Application.cpp:252,318-319` | результат `IDevice::Init()` игнорируется, работа идёт с неинициализированным устройством; `IDevice::impl` обнуляется без `delete` | 27.11.2026 | LOW | НЕТ |
| 38 | `Settings/Color.h:10` | `brightness << 24` переполняет `int` (UB); конструктор с явным `brightness` сейчас не вызывается, нужно `((uint)brightness << 24)` | 27.11.2026 | LOW | НЕТ |

---

## Порядок исправления

1. MIDDLE: 10, 23.
2. Открытые мелочи (LOW): 13, 14, 15, 16, 22, 28, 29, 30, 31, 36, 37, 38.

---

## Проверено и НЕ является багом (не переоткрывать)

- **Обнуление лога при каждом запуске (п. 7)** (`Utils/Log.cpp:55-81`) — не воспроизводится:
  в используемой версии wxWidgets `wxTextFile::Create()` для существующего файла возвращает
  `false` и не усекает его; проверка `wxFile::Exists(file_name)` истинна, и `log_file.Open()`
  открывает существующий лог с сохранённым содержимым. Проверено тестом с временным файлом;
  `CutSize()` работает.

---

## Карта файлов, где искать

```
Application.cpp                     точка входа, IDevice::Init/OnExit
MainWindow.cpp                      настройки шрифта, главное окно
Communicator/ComPort/ComPort.cpp    приём/передача, статический буфер, n = -1, ConsoleRS232::self
Communicator/UART/UART.cpp          поток чтения UART
Communicator/SPI/SPI.cpp            SPI::ReadFPGA, отказ устройства
IPPP/SCPI/SCPI.cpp                  разбор SCPI-команд, memmove
GUI/Controls/ControlDataFPGA.cpp    авто-масштаб графика
GUI/Controls/Knob.cpp               общая статическая delta
GUI/PageDebug/Notebook/Register.cpp побитовые сдвиги регистров
GUI/PageMeasures/PageMeasures.cpp   кривые эмулятора
Settings/Color.h                    упаковка цвета
Settings/Tests/Library/Library.cpp  загрузка библиотеки, утечки памяти
Utils/GlobalFunctions.cpp           интерфейсы сети
Utils/Log.cpp                       ConsoleRS232::self
Utils/String.cpp                    String::operator[]
Utils/StringUtils.cpp               String2Int
```

