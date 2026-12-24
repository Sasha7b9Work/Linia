# Баги — Linia2

Дата аудита: 27.11.2026, дополнен 24.12.2026.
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
| UART | `UART::ReaderThreadFunc` (`Communicator/UART/UART.cpp:370`), pthread | приём байтов, `recv_callback` → `SCPI::OnEventCallback` |
| ClientHTTP | рабочий поток `ClientHTTP` (`Communicator/ClientHTTP/ClientHTTP.cpp`) | отправка очереди логов и данных |

Главные открытые риски текущей редакции:

- падения, чтение/запись за границами буферов, UAF, обходы путей FTP/SFTP, ошибки отмены файловых операций, гонки при завершении и зависания UI, перечисленные ниже.

---

## Открытые

### HIGH

| № | Файл:строка | Суть | Обнаружен | Опасность | Тест |
|---|---|---|---|---|---|
| 40 | `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:68-71,130-135,148-154,192,197-199,235,691-702,765-795` | «..» попадает в `ClipboardData` и `FileOperation`, а Undo/Redo COPY/MOVE не фильтруют его: путь `destPath/..` указывает на родительский каталог, и отмена копирования/перемещения (`DeleteDirectory`/`MoveDirectory`) удаляет или переносит содержимое родителя; фильтровать «..», пустые и недопустимые имена при копировании и перед Undo/Redo, не создавать операцию без обработанных элементов | 24.12.2026 | HIGH | НЕТ |
| 41 | `GUI/PageSettings/MyComputer/ClipboardManager.h:25-31`; `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:130-135,148-154,279-306,367-400` | Поле `sourceController` не заполняется, а `HandleFTPPasteOperation` берёт исходную панель как `panel` (панель-приёмник): FTP→Local после переключения на локальную панель не работает, FTP→FTP скачивает через сессию приёмника с чужим `sourcePath`, а при cut удаляет файл не на том сервере; сохранять исходную панель/контроллер и `sourcePath`, строить удалённые пути от исходного каталога, проверять реальные host/port/path | 24.12.2026 | HIGH | НЕТ |
| 42 | `GUI/PageSettings/MyComputer/FTPController.cpp:328-342`; `GUI/PageSettings/MyComputer/FilePanelController.cpp:200-202` | Проверка `ChangeDirectory` ограничена только `StartsWith(initialPath)` и длиной: проходят `/home/user/../..` и соседний префикс `/home/user2`, поэтому просмотр, создание, удаление и загрузка выполняются вне разрешённого каталога; нормализовать/канонизировать путь (`sftp_realpath`) и проверять `path == initialPath || path.StartsWith(initialPath + "/")` | 24.12.2026 | HIGH | НЕТ |
| 43 | `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:201-216`; `GUI/PageSettings/MyComputer/FileOperations.cpp:237-266` | Локальная вставка не проверяет совпадение источника и приёмника: при Ctrl+C/Ctrl+V в том же каталоге `CopyFile(src, src, true)` может обнулить исходный файл (Unix wx), а `MoveFile` с `overwrite=true` удаляет/портит файл при `src == dst`; сравнивать нормализованные абсолютные пути и для COPY создавать копию с уникальным именем, а для MOVE считать no-op | 24.12.2026 | HIGH | НЕТ |
| 44 | `GUI/Controls/ButtonCombo.cpp:116-124`; `GUI/Controls/BmpButtonsCombo.cpp:79-87,108-112`; `GUI/Controls/SliderHidden.cpp:44-52`; `GUI/Controls/Windows.h:25-40` | Всплывающее меню биндит `wxEVT_KEY_DOWN` на родителя лямбдой с `this` попапа и не отвязывает её после `Destroy()`; следующее нажатие клавиши на родителе вызывает `Dismiss()` на удалённом объекте (UAF), а `BmpButtonPopup::OnDismiss` не сбрасывает `active_popup` (остаётся висячий указатель); биндить обработчик на попап с отвязкой при закрытии или использовать слабую ссылку, в `OnDismiss` вызывать базовый метод/сбрасывать `active_popup` | 24.12.2026 | HIGH | НЕТ |
| 45 | `Communicator/ComPort/ComPort.cpp:149-160,212-247` | Буфер приёма `ComPort` заполняется `0xFF` без NUL-терминатора и явной границы: `ExtractMessage` вызывает `SU::BeginWith`/`SU::Consist` (`strlen`/`strstr`) и неограниченный цикл поиска `'\n'`, читая за пределами `buffer[4096]`; хранить длину `bytes_in_buffer`, оставлять NUL-терминатор и ограничивать поиск длиной | 24.12.2026 | HIGH | НЕТ |
| 46 | `GUI/PageDebug/Notebook/PageSTM32.h:45`; `GUI/PageDebug/Notebook/PageSTM32.cpp:177-195,265-285`; `IPPP/SCPI/HeadSCPI.cpp:158-176` | `std::atomic<int> current_block` не инициализирован; `OnConfirmContentBlock` вызывает `CalculateParametersBlock(current_block, ...)` до проверки номера блока, при отрицательном/мусорном `current_block` вычисляется отрицательный `offset`, проверка `offset >= data.size()` не срабатывает для пустого `data`, и `CalculateCRC32(data.data() + offset, size)` читает до 2048 байт до начала буфера; инициализировать `current_block{-1}` и проверять номер блока, знак и переполнение `offset` до расчёта | 24.12.2026 | HIGH | НЕТ |
| 47 | `MainWindow.cpp:190-215`; `Application.cpp:189-220,320-342`; `IPPP/Real/RealDevice.cpp:128-183`; `GUI/PageDebug/PageDebug.cpp:14`; `GUI/PageDebug/PanelRight.cpp:18` | При закрытии окна `OnEventCloseWindow` не останавливает таймер приложения и воркеры `RealDevice`/`Keyboard`, а статические `PageDebug::self`/`PanelRight::self` не обнуляются: `CallAfter`-лямбды и таймер обращаются к удалённым панелям и к `IDevice::impl == nullptr` (особенно при сигнальном завершении с `Close(true)` и `Yield()`); останавливать таймер и воркеры до разрушения окна, обнулять `self` в деструкторах и проверять указатели в лямбдах | 24.12.2026 | HIGH | НЕТ |

### MIDDLE

| № | Файл:строка | Суть | Обнаружен | Опасность | Тест |
|---|---|---|---|---|---|
| 48 | `GUI/PageSettings/MyComputer/FileOperations.cpp:21-24` | Проверка копирования папки «в себя» `destPath.StartsWith(srcPath)` без нормализации и границы компонента пути: запрещает копирование `C:\foo` в `C:\foobar` и пропускает на Windows `c:\data\a\sub` для `C:\Data\A`, что приводит к рекурсивному копированию в себя; нормализовать пути, сравнивать без учёта регистра на Windows и проверять `dest == src || dest.StartsWith(src + sep)` | 24.12.2026 | MIDDLE | НЕТ |
| 49 | `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:297-298,385-404` | Имя файла из SFTP без проверки подставляется в локальный и временный путь: на Windows имя с `\\` или `..` выходит за пределы `destPath`, на Linux предсказуемый `/tmp/<name>` допускает коллизию/перезапись чужого файла или симлинка; валидировать имя как базовое, проверять итог внутри каталога и создавать уникальный защищённый временный файл | 24.12.2026 | MIDDLE | НЕТ |
| 50 | `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:197-235,408-421` | При ошибке на одном элементе вставки функция выходит до `AddOperation` и очистки буфера: уже скопированные/перемещённые элементы не попадают в Undo, а cut-буфер остаётся с перенесёнными файлами; собирать список реально выполненных элементов, фиксировать/откатывать частичную операцию и очищать cut-буфер только при полном успехе или удалять успешные элементы | 24.12.2026 | MIDDLE | НЕТ |
| 51 | `GUI/PageSettings/MyComputer/FilePanel.cpp:160-170` | Переименование (F2) проверяет только пустоту и совпадение имени: `../moved` выходит из каталога, `sub/file` создаёт вложенный путь, а для FTP путь `/base/../moved` обходит ограничение `initialPath`; запрещать `/`, `\\`, `.`, `..`, `:` и недопустимые символы, проверять, что итог — прямой дочерний элемент `basePath` | 24.12.2026 | MIDDLE | НЕТ |
| 52 | `GUI/Controls/Knob.h:52-71` | `KnobWidget::SetValue` ограничивает значение в поле `value`, но затем условие `value != _value` присваивает исходное неограниченное `_value`: `SetValue(150)` при диапазоне 0..100 сохраняет 150 и отправляет событие с 150; вычислить `clamped = std::clamp(_value, minValue, maxValue)` и сравнивать/присваивать/отправлять его | 24.12.2026 | MIDDLE | НЕТ |
| 53 | `GUI/Controls/TextControl.cpp:16-45`; `GUI/PageDebug/PanelRight.cpp:37` | `TextCtrlNumber` проверяет `GetValue() + цифра` без учёта курсора и выделения: после очистки поля при `min >= 10` первая цифра отклоняется (`2 < 10`), а вставка в середину проверяет не итоговое значение; валидировать итоговую строку с учётом позиции курсора и выделения или обрабатывать `wxEVT_TEXT`, допуская промежуточный ввод | 24.12.2026 | MIDDLE | НЕТ |
| 54 | `GUI/PageSettings/PageSettings.cpp:19-28`; `GUI/PageSettings/PageSettings.h:17-18` | Кнопки «Мой компьютер» и «Калибровка» привязаны к пустым лямбдам, а объявленные обработчики не реализованы — клики ничего не делают; реализовать открытие соответствующих страниц или убрать кнопки | 24.12.2026 | MIDDLE | НЕТ |
| 55 | `Communicator/UART/UART.cpp:135-139,370-416` | Внутренний `while (true)` в `ReaderThreadFunc` не проверяет `need_stop_reading`: при непрерывном потоке данных `read()` не возвращает `EAGAIN`, поток не выходит, а `UART::Close()` навсегда блокируется в `pthread_join`; проверять флаг остановки во внутреннем цикле и/или ограничивать число итераций | 24.12.2026 | MIDDLE | НЕТ |
| 56 | `Communicator/ClientHTTP/ClientHTTP.cpp:311-342` | `EscapeJson` итерирует `char` (signed на Windows): байты UTF-8 ≥ 0x80 отрицательны, попадают в `c < 32`, а `snprintf("%04x", c)` печатает 8 hex-цифр и обрезается до `\uffff`; использовать `unsigned char`, проверять `c < 0x20` и передавать `(unsigned)c` | 24.12.2026 | MIDDLE | НЕТ |
| 57 | `IPPP/Real/RealDevice.cpp:187-192,299-305,324-331` | Имена `.bin`/`.txt` формируются с точностью до секунды и открываются с усечением: повторное сохранение в ту же секунду перезаписывает предыдущие данные, а отдельные `wxDateTime::Now()` в двух функциях могут дать разные имена для пары файлов; вычислять timestamp один раз, добавлять миллисекунды/уникальный суффикс и передавать его в обе функции | 24.12.2026 | MIDDLE | НЕТ |
| 58 | `IPPP/Keyboard/Antichatter.cpp:6-15`; `IPPP/Keyboard/Keyboard.cpp:63-72`; `Utils/Timer.cpp:34-39` | Антидребезг использует `system_clock`: при переводе часов назад `timeMS < prev_time_input` на каждом вызове возвращает `prev_state` без обновления времени, ввод блокируется, а лог заполняется ошибками; использовать монотонное `steady_clock` или сбрасывать `prev_time_input`/`prev_time_change` при обратном скачке | 24.12.2026 | MIDDLE | НЕТ |
| 59 | `GUI/PageDebug/Notebook/PageChip.cpp:25-34,62-68`; `GUI/PageDebug/PanelRight.cpp:97-98` | `PageChip::AppendRegister` не добавляет регистр в `registers`, поэтому `SendAllRegisters()` перебирает пустой вектор и «Старт» не отправляет настройки ПЛИС/формирователя; добавить `registers.push_back(reg)` | 24.12.2026 | MIDDLE | НЕТ |
| 60 | `GUI/PageDebug/Notebook/Register.cpp:559-567,617-636,766-803`; `GUI/PageDebug/Notebook/Register.h:209-240` | `RegDAC::NumBitsValue()` всегда возвращает `BitDepth() - 4` (модель AD5443), но у `RegAD5531` все биты являются данными (описания в `PageChannelB/S` задают полную разрядность): ручка и слайдер управляют только младшими 10/8/12 битами, верхние биты не меняются; сделать число значащих бит/геометрию слайдера зависимыми от типа ЦАП (для AD5531 — полная `BitDepth()`) | 24.12.2026 | MIDDLE | НЕТ |
| 61 | `GUI/PageMeasures/PageMeasures.cpp:76-84,87-120`; `MainWindow.cpp:220-230` | `PageMeasures::FullScreen()` только меняет флаг, но не вызывает `Init()`: размер/позиция панели и bitmap остаются прежними (обычный размер), а `GridNew` переключает сетку на 16/12 — полноэкранный режим не работает; при изменении флага вызывать `Init()` и пересчитывать центр | 24.12.2026 | MIDDLE | НЕТ |
| 62 | `GUI/PageDebug/Notebook/Register.cpp:427-435,451-478,820-823` | `Register::SaveValueToConfig()` вызывает только `SET::GetValue(...)->Save()`, не записывая в настройку текущее значение из `chboxes`: при каждом клике/выборе в конфиг пишется старое загруженное значение, и изменения теряются при аварийном завершении; перед `Save()` вызывать `Set(GetValue())` | 24.12.2026 | MIDDLE | НЕТ |
| 63 | `GUI/PageMeasures/Grid/GridNew.cpp:79-108,306-309,393-446,709-740` | `GridNew::MoveCenterOn` не ограничивает `offset`, а `Draw` запускает циклы пунктирных линий от `coord_zero` до краёв окна без отсечения невидимых линий: после серии перетаскиваний центр уходит на десятки тысяч пикселей и `wxEVT_PAINT` выполняет сотни тысяч отрисовок, зависая; ограничивать смещение и отсекать циклы по видимой области | 24.12.2026 | MIDDLE | НЕТ |
| 64 | `GUI/PageTests/Entities/GroupParameters.cpp:1047-1066,1092-1104,1136-1163,1187-1213`; `GUI/PageTests/MeasurersSourcers.cpp:113-124` | `FindByName()` возвращает `nullptr`, если контролы ещё не созданы (`CreateControls` вызывается только в `Draw`), но `OnChangedScanMode`, `Ampermeter/SourceVoltage/Scanner::FillAllControls` сразу разыменовывают результат: нажатие кнопки коммутатора до первой отрисовки `PanelViewTest` приводит к падению в `->SetChoices()`; проверять `nullptr` или создавать контролы до обработки событий | 24.12.2026 | MIDDLE | НЕТ |
| 65 | `GUI/PageDebug/Notebook/PageChip.cpp:37-59`; `GUI/PageDebug/Notebook/PageChip.h:25` | `OnRightClick` сохраняет в член `itemReturn` указатель на элемент локального `wxMenu`, который уничтожается после `PopupMenu`, и при каждом правом клике добавляет ещё один обработчик `wxEVT_MENU`: обработчики накапливаются, а `itemReturn` остаётся висячим; хранить id пункта локально и привязывать обработчик к меню/отвязывать после показа | 24.12.2026 | MIDDLE | НЕТ |
| 66 | `GUI/PageDebug/Notebook/PainterRegister.cpp:234-270` | `DrawTextInCenter` уменьшает `size--` в цикле `while (textWidth >= width)` без нижней границы; при `size == -1` `GetDefaultFont` не меняет базовый шрифт 7 pt, и если длинный текст не помещается, цикл не завершается (зависание paint); ограничить цикл минимальным размером и корректно выходить при достижении границы | 24.12.2026 | MIDDLE | НЕТ |

---

## Открытые мелочи (LOW)

| № | Файл:строка | Суть | Обнаружен | Опасность | Тест |
|---|---|---|---|---|---|
| 67 | `Utils/String.cpp:116-134,144-160` | `String::RemoveFromBegin` не проверяет `0 <= numSymbols <= Size()` (отрицательный размер `Allocate`/`strcpy(nullptr)`), а `Append(str, numSymbols)` не сверяет `numSymbols` с `strlen(str)` и может читать за пределами `str`; проверять границы и очищать строку при удалении всей длины | 24.12.2026 | LOW | НЕТ |
| 68 | `GUI/Controls/Painter.cpp:10-26,39-44`; `GUI/Controls/Painter.h:15-40` | `Painter` выделяет `wxBitmap` через `new` в конструкторе, но не имеет деструктора и никогда его не удаляет (утечка растровых/GDI-ресурсов у `ControlDataFPGA` и каждого `CheckBoxBit`); добавить деструктор с удалением `gc` и `bitmap`, в `EndPaint` удалять `gc` до отвязки bitmap | 24.12.2026 | LOW | НЕТ |
| 69 | `GUI/Controls/ControlDataFPGA.cpp:115-120` | Цикл отрисовки идёт до `painter->GetSize().x` (183), а буфер содержит `POINTS_IN_SAMPLE_ADC` (200) отсчётов: последние 17 отсчётов не отображаются, среднее считается по всем 200; при увеличении ширины возможен выход за границу `data`; итерировать по `POINTS_IN_SAMPLE_ADC` с масштабированием по X или явно ограничивать выборку | 24.12.2026 | LOW | НЕТ |
| 70 | `Communicator/ComPort/rs232.cpp:213-266,325-359` | Ошибки Linux `RS232_OpenComport` оставляют дескриптор открытым и/или вызывают `flock(LOCK_UN)` после `close`, а в ветках `TIOCMGET`/`TIOCMSET` `close()` вообще отсутствует; `RS232_CloseComport` ограничен `MAX_PORTS=32` при `RS232_PORTNR=38`; свести все ветки к `flock(LOCK_UN)` до `close`, закрывать fd и сбрасывать `Cport` в -1, использовать `RS232_PORTNR` | 24.12.2026 | LOW | НЕТ |

---

## Проверено и НЕ является багом (не переоткрывать)

- **Обнуление лога при каждом запуске (п. 7)** (`Utils/Log.cpp:55-81`) — не воспроизводится:
  в используемой версии wxWidgets `wxTextFile::Create()` для существующего файла возвращает
  `false` и не усекает его; проверка `wxFile::Exists(file_name)` истинна, и `log_file.Open()`
  открывает существующий лог с сохранённым содержимым. Проверено тестом с временным файлом;
  `CutSize()` работает.

---

## Исправленные

| № | Название | Файл:строка | Обнаружен | Опасность | Исправлен | Тест |
|---|---|---|---|---|---|---|
| 1 | `vsprintf` без проверки размера буфера | `Utils/Log.cpp:154,180,206,244`; `IPPP/Real/RealDevice.cpp:105`; `IPPP/Emulator/EmulatorDevice.cpp:60` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 2 | `Push` без контроля границ, переполнение буфера приёма | `IPPP/SCPI/SCPI.cpp:81-90` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 3 | Результат `FindMember()` разыменовывался без проверки на `MemberEnd()` | `Settings/FileJSON.cpp:152,191,213` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 4 | `WaitWord()` зацикливается навсегда, если слово не пришло | `Communicator/ComPort/ComPort.cpp:254-274` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 5 | `SplitToWords` копирует строку в стековый буфер без контроля длины | `Utils/StringUtils.cpp:122-132` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 6 | Динамические данные передаются как строка формата | `Utils/Log.cpp:157,183,209,247`; `Windows/ConsoleRS232.cpp:81` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 8 | Чтение за концом строки при разборе параметров `UPGRADE` | `IPPP/SCPI/HeadSCPI.cpp:15-55,133-199` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`SCPITest_UpgradeInvalidRejected`) |
| 9 | Жёстко заданный Linux-путь для бинарного файла данных | `IPPP/Real/RealDevice.cpp:264-342` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`FileOpTest_DataDirectory`) |
| 10 | Утечки памяти при загрузке библиотеки | `Settings/Tests/Library/Library.cpp:9-82,85-120` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`UnitsTest_LibraryNoLeaksOnRem`) |
| 11 | `BitSet128::FromASCII`: переполнение буфера и всегда нулевая старшая половина | `defines.cpp:20-35` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`UnitsTest_BitSet128FromASCII`) |
| 12 | Нет обнаружения переполнения кольцевого буфера | `Utils/RingBuffer.cpp:6-47` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`UnitsTest_RingBufferOverflow`) |
| 13 | `interfaces[0]` без проверки на пустоту в `GetSelfIP` | `Utils/GlobalFunctions.cpp:296-301` | 27.11.2026 | LOW | 24.12.2026 | НЕТ |
| 14 | Разыменование `ConsoleRS232::self` без проверки | `Utils/Log.cpp:163-166,189-192`; `Communicator/ComPort/ComPort.cpp:178-181`; `MainWindow.cpp:103-105` | 27.11.2026 | LOW | 24.12.2026 | ДА (`GUITest_LogWithoutConsole`) |
| 15 | `String2Int`: выход за `'\0'` на пустой строке и переполнение `int` | `Utils/StringUtils.cpp:15-47` | 27.11.2026 | LOW | 24.12.2026 | ДА (`UnitsTest_String2Int`) |
| 16 | `String::operator[]` при отрицательном индексе читает память до буфера | `Utils/String.cpp:191-201` | 27.11.2026 | LOW | 24.12.2026 | ДА (`UnitsTest_StringNegativeIndex`) |
| 17 | Потеря данных при частичной записи в UART | `Communicator/UART/UART.cpp:177-249` | 27.11.2026 | HIGH | 10.12.2026 | НЕТ |
| 18 | Обращение к `wxTextCtrl` из рабочего потока | `Windows/ConsoleRS232.cpp:142-150` | 27.11.2026 | HIGH | 11.12.2026 | ДА (`GUITest_AddLineFromThread`) |
| 19 | Неинициализированные данные при отказе SPI | `IPPP/Real/RealDevice.cpp:183-261,274-289` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`UnitsTest_SPIReadFrame`) |
| 20 | Мьютекс очереди удерживается во время `sleep(1 с)` | `Communicator/ClientHTTP/ClientHTTP.cpp:383-435` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`CommTest_QueueMutexNotHeldDuringBackoff`) |
| 21 | `connect()` не ограничен таймаутом | `Communicator/ClientHTTP/ClientHTTP.cpp:50-161,484` | 27.11.2026 | LOW | 24.12.2026 | ДА (`CommTest_ConnectTimeout`) |
| 22 | `memmove` в `RemoveMessage` копирует данные за пределами сообщения | `IPPP/SCPI/SCPI.cpp:173-188` | 27.11.2026 | LOW | 24.12.2026 | ДА (`SCPITest_RemoveMessageNoOvercopy`) |
| 23 | Ошибка чтения (`-1`) воспринимается как принятые данные | `Communicator/ComPort/ComPort.cpp:160-201` | 27.11.2026 | MIDDLE | 24.12.2026 | НЕТ |
| 24 | «Вырезать и вставить» на FTP в том же каталоге удаляет файл | `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:45-60,375-383` | 27.11.2026 | HIGH | 11.12.2026 | ДА (`FileOpTest_SameFTPSourceAndDestination`) |
| 25 | Разыменование `OStT::current == nullptr` | `GUI/PageTests/PanelViewTest.cpp:61-105`; `GUI/PageTests/MeasurersSourcers.cpp:41-65`; `GUI/PageTests/SpecificControls.cpp:25-93` | 27.11.2026 | HIGH | 11.12.2026 | ДА (`GUITest_UnsupportedUGO`) |
| 26 | Undo для MOVE удаляет перемещённые файлы | `GUI/PageSettings/MyComputer/FilePanelOperations.cpp:63-98,675-720` | 27.11.2026 | HIGH | 24.12.2026 | ДА (`FileOpTest_UndoMove`) |
| 27 | Повторный `Find('/')` с начала строки ломает разбор FTP-пути | `GUI/PageSettings/MyComputer/FilePanelController.cpp:18-54,200,410` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`FileOpTest_FTPPathParsing`) |
| 28 | `GraphMeasure::CreateForEmulator` создаёт кривые дважды и не освобождает их | `GUI/PageMeasures/PageMeasures.cpp:55,61-73` | 27.11.2026 | LOW | 24.12.2026 | ДА (`GUITest_PageMeasuresEntities`) |
| 29 | Деление на ноль при авто-масштабе постоянного сигнала | `GUI/Controls/ControlDataFPGA.cpp:106-113` | 27.11.2026 | LOW | 24.12.2026 | ДА (`GUITest_ControlDataFPGAAutoScale`) |
| 30 | Общая статическая `delta` в `KnobWidget` | `GUI/Controls/Knob.h:78,87,102,116` | 27.11.2026 | LOW | 24.12.2026 | ДА (`GUITest_KnobDeltaReset`) |
| 31 | Сдвиг в знаковый бит при работе с 32-разрядным регистром | `GUI/PageDebug/Notebook/Register.cpp:647,659` | 27.11.2026 | LOW | 24.12.2026 | ДА (`GUITest_Register32Bit`) |
| 32 | `SU::GetWord` копирует слово без контроля длины | `Utils/StringUtils.cpp:87-111`; `Utils/String.cpp:204-219` | 27.11.2026 | HIGH | 24.12.2026 | ДА (`UnitsTest_GetWordBounds`) |
| 33 | Гонка доступа к `RingBuffer` между потоком UART и главным потоком | `Utils/RingBuffer.h:10-19`; `Utils/RingBuffer.cpp:6-55` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`UnitsTest_RingBufferThreadSafe`) |
| 34 | Нет проверки, что корень JSON — объект | `Settings/FileJSON.cpp:67-72`; `Settings/Tests/Library/Library.cpp:37-42` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`FileOpTest_JSONRootNotObject`) |
| 35 | Неверные максимальные значения в таблицах диапазонов | `Settings/Tests/Ranges.cpp:21,43` | 27.11.2026 | MIDDLE | 24.12.2026 | ДА (`DataTest_RangeMaxValues`) |
| 36 | Настройки шрифта из конфигурации не применялись | `MainWindow.cpp:141,157,165-166` | 27.11.2026 | LOW | 24.12.2026 | ДА (`GUITest_FontFromConfig`) |
| 37 | Результат `IDevice::Init()` игнорировался, `IDevice::impl` не удалялся | `Application.cpp:252-267,324-327`; `IPPP/IDevice.h:18`; `IPPP/Real/RealDevice.cpp:41-47` | 27.11.2026 | LOW | 24.12.2026 | ДА (`UnitsTest_IDeviceDestroy`) |
| 38 | Переполнение `int` при сдвиге яркости цвета | `Settings/Color.h:10` | 27.11.2026 | LOW | 24.12.2026 | ДА (`UnitsTest_ColorPacking`) |
| 39 | Кириллица в логе и консоли сохранялась в двойной кодировке | `Utils/Log.cpp:20-30,100-259` | 27.11.2026 | MIDDLE | 11.12.2026 | НЕТ |

