# Баги — Linia2

Дата аудита: 27.11.2026.
Область: `sources/Linia2/src` (C++, wxWidgets, pthreads).
Платформы: Linux / Windows.

**Формат ведения:**
- сквозная нумерация ошибок;
- строка метаданных у каждой ошибки: опасность | файл | дата обнаружения;
- у каждой ошибки — метка Тест: ДА (имя теста) или Тест: НЕТ; ДА ставится только при наличии прямого регресс-теста на баг;
- открытые баги описаны здесь полностью, с предлагаемым исправлением;
- после исправления подробное описание удаляется; в таблице «Исправленные» остаётся
  строка с кратким содержанием бага, датой обнаружения, опасностью, датой фикса и меткой теста.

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

| № | Название | Файл:строка | Обнаружен | Опасность | Исправлен | Тест |
|---|---|---|---|---|---|---|
| 1 | `vsprintf` без проверки размера буфера | `Utils/Log.cpp:154,177,200,238`; `IPPP/Real/RealDevice.cpp:95`; `IPPP/Emulator/EmulatorDevice.cpp:60` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 2 | `Push` без контроля границ, переполнение буфера приёма | `IPPP/SCPI/SCPI.cpp:81-90` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 3 | Результат `FindMember()` разыменовывался без проверки на `MemberEnd()` | `Settings/FileJSON.cpp:145,184,206` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 4 | `WaitWord()` зацикливается навсегда, если слово не пришло | `Communicator/ComPort/ComPort.cpp:251-269` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 5 | `SplitToWords` копирует строку в стековый буфер без контроля длины | `Utils/StringUtils.cpp:120-129` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 6 | Динамические данные передаются как строка формата | `Utils/Log.cpp:157,180,203,241`; `Windows/ConsoleRS232.cpp:81` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 8 | Чтение за концом строки при разборе параметров `UPGRADE` | `IPPP/SCPI/HeadSCPI.cpp:15-55,133-193` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`SCPITest_UpgradeInvalidRejected`) |
| 9 | Жёстко заданный Linux-путь для бинарного файла данных | `IPPP/Real/RealDevice.cpp:254-315` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`FileOpTest_DataDirectory`) |
| 10 | Утечки памяти при загрузке библиотеки | `Settings/Tests/Library/Library.cpp:9-72,85-116` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`UnitsTest_LibraryNoLeaksOnRem`) |
| 11 | `BitSet128::FromASCII`: переполнение буфера и всегда нулевая старшая половина | `defines.cpp:20-36` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`UnitsTest_BitSet128FromASCII`) |
| 12 | Нет обнаружения переполнения кольцевого буфера | `Utils/RingBuffer.cpp:6-49` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`UnitsTest_RingBufferOverflow`) |
| 15 | `String2Int`: выход за `'\0'` на пустой строке и переполнение `int` | `Utils/StringUtils.cpp:15-47` | 27.11.2026 | LOW | 24.12.2026 | ДА (`UnitsTest_String2Int`) |
| 17 | Потеря данных при частичной записи в UART | `Communicator/UART/UART.cpp:177-210` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 18 | Обращение к `wxTextCtrl` из рабочего потока | `Windows/ConsoleRS232.cpp:142-150` | 27.11.2026 | HIGH | 11.12.2026 | ДА (`GUITest_AddLineFromThread`) |
| 19 | Неинициализированные данные при отказе SPI | `IPPP/Real/RealDevice.cpp:173-253,264-281` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`UnitsTest_SPIReadFrame`) |
| 20 | Мьютекс очереди удерживается во время `sleep(1 с)` | `Communicator/ClientHTTP/ClientHTTP.cpp:383-435` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`CommTest_QueueMutexNotHeldDuringBackoff`) |
| 21 | `connect()` не ограничен таймаутом | `Communicator/ClientHTTP/ClientHTTP.cpp:50-158,484` | 27.11.2026 | LOW | 24.12.2026 | ДА (`CommTest_ConnectTimeout`) |
| 23 | Ошибка чтения (`-1`) воспринимается как принятые данные | `Communicator/ComPort/ComPort.cpp:160-198` | 27.11.2026 | MIDDLE | 24.12.2026 | НЕТ |
| 24 | «Вырезать и вставить» на FTP в том же каталоге удаляет файл | `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:45-60,375-399` | 27.11.2026 | HIGH | 11.12.2026 | ДА (`FileOpTest_SameFTPSourceAndDestination`) |
| 25 | Разыменование `OStT::current == nullptr` | `GUI/PageTests/PanelViewTest.cpp:61-150`; `GUI/PageTests/MeasurersSourcers.cpp:41-65`; `GUI/PageTests/SpecificControls.cpp:25-95` | 27.11.2026 | HIGH | 11.12.2026 | ДА (`GUITest_UnsupportedUGO`) |
| 26 | Undo для MOVE удаляет перемещённые файлы | `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:63-98,675-725` | 27.11.2026 | HIGH | 24.12.2026 | ДА (`FileOpTest_UndoMove`) |
| 27 | Повторный `Find('/')` с начала строки ломает разбор FTP-пути | `GUI/PageSettings/MyComputer/FilePanelController.cpp:18-56,200,410` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`FileOpTest_FTPPathParsing`) |
| 28 | `GraphMeasure::CreateForEmulator` создаёт кривые дважды и не освобождает их | `GUI/PageMeasures/PageMeasures.cpp:55,112` | 27.11.2026 | LOW | 24.12.2026 | ДА (`GUITest_PageMeasuresEntities`) |
| 30 | Общая статическая `delta` в `KnobWidget` | `GUI/Controls/Knob.cpp:16` | 27.11.2026 | LOW | 24.12.2026 | ДА (`GUITest_KnobDeltaReset`) |
| 32 | `SU::GetWord` копирует слово без контроля длины | `Utils/StringUtils.cpp:85-105`; `Utils/String.cpp:204-219` | 27.11.2026 | HIGH | 24.12.2026 | ДА (`UnitsTest_GetWordBounds`) |
| 33 | Гонка доступа к `RingBuffer` между потоком UART и главным потоком | `Utils/RingBuffer.h:10-19`; `Utils/RingBuffer.cpp:6-55` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`UnitsTest_RingBufferThreadSafe`) |
| 34 | Нет проверки, что корень JSON — объект | `Settings/FileJSON.cpp:67-73`; `Settings/Tests/Library/Library.cpp:19-26` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`FileOpTest_JSONRootNotObject`) |
| 35 | Неверные максимальные значения в таблицах диапазонов | `Settings/Tests/Ranges.cpp:21,43` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`DataTest_RangeMaxValues`) |
| 36 | Настройки шрифта из конфигурации не применялись | `MainWindow.cpp:141,157,165-166` | 27.11.2026 | LOW | 24.12.2026 | ДА (`GUITest_FontFromConfig`) |
| 39 | Кириллица в логе и консоли сохранялась в двойной кодировке | `Utils/Log.cpp:20-31,100-257` | 27.11.2026 | MIDDLE | 11.12.2026 | НЕТ |

---

## Открытые

### MIDDLE

Открытых багов этой категории нет.

---

## Открытые мелочи (LOW)

| № | Файл:строка | Суть | Обнаружен | Опасность | Тест |
|---|---|---|---|---|---|
| 13 | `Utils/GlobalFunctions.cpp:296` | `interfaces[0]` без проверки на пустоту; при успешном `GetAdaptersAddresses` с пустым списком — UB, проверять `!interfaces.empty()` и возвращать `""` | 27.11.2026 | LOW | НЕТ |
| 14 | `Communicator/ComPort/ComPort.cpp:178`; `Utils/Log.cpp:163,186` | разыменование `ConsoleRS232::self` без проверки (приём до создания/после закрытия консоли); добавить проверку как в `Log::Write()` | 27.11.2026 | LOW | НЕТ |
| 16 | `Utils/String.cpp:191-201` | `operator[]` при `i < 0` возвращает `buffer[i]` до начала буфера; условие `i < 0 || Size() < i` | 27.11.2026 | LOW | НЕТ |
| 22 | `IPPP/SCPI/SCPI.cpp:179` | `memmove` копирует на 2 байта больше (`pointer - pos + 1` вместо `pointer - pos - 1`), возможный выход за границу; исправить длину и убрать `//-V201` | 27.11.2026 | LOW | НЕТ |
| 29 | `GUI/Controls/ControlDataFPGA.cpp:106-110` | при авто-масштабе постоянного сигнала `max_value == min_value` — деление на ноль, `NaN` и UB при приведении к `int` | 27.11.2026 | LOW | НЕТ |
| 31 | `GUI/PageDebug/Notebook/Register.cpp:647,659` | `1 << i` при `i == 31` — сдвиг в знаковый бит (UB); реально используется 32 разряда, нужно `1u << i` | 27.11.2026 | LOW | НЕТ |
| 37 | `Application.cpp:252,318-319` | результат `IDevice::Init()` игнорируется, работа идёт с неинициализированным устройством; `IDevice::impl` обнуляется без `delete` | 27.11.2026 | LOW | НЕТ |
| 38 | `Settings/Color.h:10` | `brightness << 24` переполняет `int` (UB); конструктор с явным `brightness` сейчас не вызывается, нужно `((uint)brightness << 24)` | 27.11.2026 | LOW | НЕТ |

---

## Порядок исправления

1. Открытые мелочи (LOW): 13, 14, 16, 22, 29, 31, 37, 38.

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
Communicator/ComPort/ComPort.cpp    приём/передача, ConsoleRS232::self
Communicator/UART/UART.cpp          поток чтения UART
IPPP/SCPI/SCPI.cpp                  разбор SCPI-команд, memmove
GUI/Controls/ControlDataFPGA.cpp    авто-масштаб графика
GUI/Controls/Knob.cpp               общая статическая delta
GUI/PageDebug/Notebook/Register.cpp побитовые сдвиги регистров
Settings/Color.h                    упаковка цвета
Utils/GlobalFunctions.cpp           интерфейсы сети
Utils/Log.cpp                       ConsoleRS232::self
Utils/String.cpp                    String::operator[]
```

