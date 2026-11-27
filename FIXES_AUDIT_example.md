# Исправленные баги — Card Issuing Center (CIC)

Предыдущая версия аудита: `BUGS_AUDIT.md` от 18.11.2026.
Здесь — что было найдено и как исправлено в коде, с датами проверок и фрагментами кода.

---

## 1. 🔴 Падение при старте — `btnOpen` до создания [Исправлено 27.11.2026, степень 10/10]

**Файл:** `Panels/PanelMaster/PanelLeft/PageOffline.cpp`

**Было:** `btnOpen->SetLabel(...)` вызывался на строке 36, но `btnOpen = nullptr` (заголовок, строка 30). Кнопка создавалась только на строке 42 → крэш при перезапуске с сохранённым именем файла.

```cpp
// СТАРЫЙ КОД (до исправления):
btnOpen->SetLabel(SET::OFFLINE::file_cards.Get()); // строка 36 — nullptr-deref!
...
btnOpen = new Button(this, _L("Выбрать"));        // строка 42
```

**Стало:** блок чтения из конфига перенесён после создания кнопки:

```cpp
btnOpen = new Button(this, _L("Выбрать"));         // строка 36
btnOpen->SetAbsoluteSize({ BUTTON_WIDTH_BIG, -1 });
btnOpen->SetToolTip(_L("Hint choice list offline"));

if (!SET::OFFLINE::file_cards.Get().IsEmpty())     // строка 40 — безопасно
{
    btnOpen->SetLabel(SET::OFFLINE::file_cards.Get());
    file_name = SET::OFFLINE::file_cards.Get();
}
btnOpen->Bind(wxEVT_BUTTON, &PageOffline::OnEventButton, this);
```

---

## 2. 🔴 Переполнение буфера прошивки — файл > 10 МБ [Исправлено 27.11.2026, степень 10/10]

**Файл:** `Panels/Dialogs/UpgradeDialog.cpp:135-185`

**Было:** размер файла не проверялся перед чтением в статический массив `data[10MB]`.

```cpp
// СТАРЫЙ КОД (до исправления):
static uint8 data[10 * 1024 * 1024];
all_bytes = (int)file.Length();
file.Read(data, (uint)all_bytes);   // читает что угодно без проверки!
```

**Стало:** добавлена проверка на строках 162-172:

```cpp
constexpr int MAX_SIZE = (int)sizeof(data);

if (all_bytes <= 0 || all_bytes > MAX_SIZE)
{
    LOG_ERROR("Недопустимый размер файла прошивки %d (максимум %d байт)", all_bytes, MAX_SIZE);
    file.Close();
    wxMessageBox(wxString::Format(_L("Размер файла прошивки не должен превышать %d МБ"), MAX_SIZE / (1024 * 1024)),
                 _L("Ошибка"), wxICON_ERROR);
    return;
}
```

---

## 3. 🔴 OOB-чтение по OFFSET/SIZE от устройства [Исправлено 27.11.2026, степень 9/10]

**Файлы:** `Panels/Dialogs/UpgradeDialog.cpp:192-223`, `Panels/Dialogs/LoadSoundDialog.cpp:427-438`

**Было:** `OFFSET`/`SIZE` из ответа устройства без проверки границ — отрицательный offset читает ПОЗАДИ буфера.

```cpp
// СТАРЫЙ КОД (до исправления):
int offset = 0, size = 256;
if (ToInt(&offset) && ToInt(&size))
    Reader::SendBuffer(data + offset, size);   // любой offset, любое size!
```

**Стало:** проверка границ в обоих местах:

```cpp
// UpgradeDialog.cpp:207-213:
if (offset < 0 || size < 0 || offset > MAX_SIZE || size > MAX_SIZE - offset)
{
    LOG_ERROR("Некорректные параметры пакета прошивки: OFFSET=%d SIZE=%d", offset, size);
    return;
}

// LoadSoundDialog.cpp:429-436:
if (offset < 0 || num_bytes < 0 ||
    offset > Binary::size || num_bytes > Binary::size - offset)
{
    LOG_ERROR("Некорректные параметры пакета звука: OFFSET=%d SIZE=%d (размер %d)", offset, num_bytes, Binary::size);
    return;
}
```

---

## 4. 🔴 Use-after-free диалогов [Исправлено 27.11.2026, степень 9/10]

**Файлы:** `UpgradeDialog`, `KeysSL0Dialog`, `EnterKeysSL0Dialog`, `PageColors`

**Было:** деструкторы не сбрасывали `self`, колбэк `ComPort::CallbackOnReceive` не снимался. При закрытии окна во время фонового процесса следующий пакет данных дергал мёртвый объект.

```cpp
// СТАРЫЙ КОД (до исправления):
UpgradeDialog::~UpgradeDialog() { }  // пустой деструктор — self остаётся висеть!
```

**Стало:** все деструкторы теперь корректно чистят себя:

```cpp
// UpgradeDialog.cpp:63-76:
UpgradeDialog::~UpgradeDialog()
{
    if (self == this)
        self = nullptr;

    if (in_progress)
    {
        in_progress = false;
        ComPort::CallbackOnReceive::Reset();
    }
}

// KeysSL0Dialog.cpp:53-58:
KeysSL0Dialog::~KeysSL0Dialog()
{
    if (self == this)
        self = nullptr;
}

// PageColors.cpp:54-61:
PageColors::~PageColors()
{
    if (self == this)
        self = nullptr;
    ColorDialog::Delete();
}
```

Кроме того, `Card.cpp:203-214`: вызовы `Close()` для `EnterKeysSL0Dialog::self` и `KeysSL0Dialog::self` обернуты в `wxTheApp->CallAfter(...)`.

---

## 5. 🔴 Гонка на COM-буфере: GUI ↔ ConnectThread [Исправлено 27.11.2026, степень 10/10]

**Файл:** `Communicator/ComPort.cpp:214-309` (`UpdateConnected`)

**Было:** два потока писали в один статический буфер без синхронизации:
- GUI-таймер → `ComPort::Update()` (~100 раз/с)
- ConnectThread → `ComPort::TryConnect()` (~каждые 400 мс)

Последствия: мусор в парсере, отрицательный размер в `ReadFile`, heap corruption.

**Стало:** добавлен рекурсивный mutex на весь разбор (строки 220-222):

```cpp
void ComPort::UpdateConnected()
{
    static std::recursive_mutex mutex;          // строка 220

    std::lock_guard<std::recursive_mutex> lock(mutex);  // строка 221

    if (IsConnected())
    {
        ...
    }
}
```

Рекурсивный: колбёк приёма может вызвать `WaitWord()` → `UpdateConnected()` из этого же потока.

---

## 6. 🔴 GUI-вызовы из фонового потока [Исправлено 27.11.2026, степень 10/10]

**Файлы:** `Reader/Reader.cpp`, `Reader/Card.cpp`, `ConnectThread.cpp`

**Было:** прямые вызовы `SetLabel()`, `Enable()`, `MessageDialog::ShowModal()` из потоков подключения и сервера.

**Стало:** все GUI-обращения обёрнуты в `wxTheApp->CallAfter(...)`. Примеры:

```cpp
// Reader/Reader.cpp:45-51 (_CallbackOnConnect):
wxTheApp->CallAfter([]
    {
        if (MainWindow::self)
            MainWindow::self->CallbackOnReaderConnected(true);
    });

// Reader/Reader.cpp:337-343 (ProcessCardFail):
wxTheApp->CallAfter([label]
    {
        if (MainWindow::self)
            MainWindow::self->btnCard->SetLabel(label);
    });

// Reader/Card.cpp:228-245 (SetEnabled):
wxTheApp->CallAfter([enable, card_label]
    {
        if (MainWindow::self == nullptr || PanelMaster::self == nullptr || PanelUser::self == nullptr)
            return;
        MainWindow::self->btnCard->SetLabel(card_label);
        PanelMaster::self->write->btnWrite->Enable(enable);
        PanelUser::self->btnWrite->Enable(enable);
    });

// CardInfoDialog.cpp:74-105 (Fill):
wxTheApp->CallAfter([]
    {
        CardInfoDialog *dialog = CardInfoDialog::self;
        if (dialog == nullptr) return;
        ...
        dialog->Layout();
    });
```

Отдельная проверка показала: `ConnectThread.cpp:31,37` (чтение состояния GUI из ConnectThread) — это чтение флагов `volatile`/atomic через API, которое безопасно (нет изменения состояния).

---

## 7. 🔴 Исключение `std::stoll` → `std::terminate` [Исправлено 27.11.2026, степень 9/10]

**Файл:** `Reader/Card.cpp:148`

**Было:** `std::stoll(buffer, nullptr, 16)` бросал исключение на любом не-hex символе из ответа устройства. Единственный `catch` во всём проекте — `ConnectThread.cpp:41` (не в GUI-потоке).

**Стало:** замена на `strtoull` + ручная проверка каждого символа (строки 163-173):

```cpp
for (int j = 0; j < 8; j++)
{
    if (!IsHexDigit(buffer[j]))   // строка 164
    {
        LOG_ERROR("Некорректный символ '%c' в конфигурации мастер-карты", buffer[j]);
        return false;
    }
}
*pointer_set++ = (uint)std::strtoull(buffer, nullptr, 16);  // строка 173 — не бросает!
```

Функция `IsHexDigit` определена на строках 49-54.

---

## 8. 🔴 `Server::Destroy()` — вечное зависание или поток-зомби [Исправлено 27.11.2026, степень 8/10]

**Файл:** `DataBase/Server/ServerSend.cpp:34-82`

**Было:** один флаг значил и «работает», и «завершён». Busy-wait `while(!flag) {}`. `volatile bool*` вместо атомарности.

```cpp
// СТАРЫЙ КОД (до исправления):
void Server::Destroy() {
    is_running_thread = false;
    while (!is_running_thread) { }           // busy-wait 100% CPU!
}
```

**Стало:** единый `std::atomic<bool>` + `join()`:

```cpp
// ServerSend.cpp:18, 66, 72-82:
static std::atomic<bool> is_running_thread{ false };

void Server::Create()
{
    server_thread = std::thread(FuncThreadServer);
}

void Server::Destroy()
{
    if (!server_thread.joinable()) return;
    is_running_thread = false;
    server_thread.join();  // корректное ожидание завершения
}
```

---

## 9. 🔴 Форматная строка из данных устройства → краш на Linux [Исправлено 27.11.2026, степень 8/10]

**Файл:** `Utils/Log.cpp:54-72`

**Было:** `printf(line)` где `line` — сырые данные устройства. `%` → segfault, `%n` → запись в память.

**Стало:**

```cpp
void Log::WriteLine(const wxString &line)
{
#ifndef _WIN32
    printf("%s\n", line.utf8_str().data());  // строка 61 — безопасный вывод
    fflush(stdout);
#endif
    log_file.AddLine(line);
    ...
}
```

---

## 10. 🔴 `LoadSoundDialog::self == nullptr` во время загрузки [Исправлено 27.11.2026, степень 8/10]

**Файл:** `Panels/Dialogs/LoadSoundDialog.cpp:394,438,442-458,485-498`

**Было:** загрузка шла асинхронно по колбэку приёма. Закрыли окно → следующий `#DATA` → `self->btnStartLoad->SetLabel(...)` на null.

**Стало:** все пути проверяют `self`:

```cpp
// WriteInfo():
void Downloader::WriteInfo()
{
    if (LoadSoundDialog::self == nullptr) return;  // строка 444
    ...
    LoadSoundDialog::self->btnStartLoad->SetLabel(...);
}

// ContinueDownload():
else if (buffer.FirstBytesIs("#END"))
{
    ...
    if (LoadSoundDialog::self)   // строка 495
        LoadSoundDialog::self->Close();
    ...
}
```

+ Деструктор `~LoadSoundDialog()` снимает колбэк `ComPort::CallbackOnReceive::Reset()` (строки 103-108).

---

## Из раздела 3: также исправленные пункты

### `rs232.cpp:846` — `int n` не инициализирована [Исправлено 27.11.2026]

**Стало:** `DWORD n = 0;` (инициализирована). Проверка возврата `ReadFile` тоже есть.

### `ListCards.cpp:332-349` — всегда возвращала true [Исправлено 27.11.2026]

**Стало:** делегирует `return CardsDB::ReadCard(id, info);` (строка 345), которая возвращает фактический результат из базы.

### `DataBasePasswords.cpp:128-131` — OOB без проверки [Исправлено 27.11.2026]

**Стало:** проверка `i < 0 || i >= passwords.size()` на строке 130.

### `String.cpp:155-171` — отрицательный Allocate [Исправлено 27.11.2026]

**Стало:** проверка `numSymbols >= size` (строка 164) предотвращает отрицательный `Allocate`.

### `String.cpp:194-204` — отрицательный `operator[]` [Исправлено 27.11.2026]

**Стало:** проверка `i < 0` на строке 208.

### `PageWrite.cpp:113-124` — `%d` с `uint64` [Исправлено 27.11.2026]

**Стало:** используется `PRIu64` (строки 86-87, 95) для `uint64` полей.

### `DataBaseCards.cpp:90-133` — переполнение стека [Латентно, не исправлено]

Буфер `uint8 bytes[10240]` на стеке. Зовут с `num_cards = 600` сейчас — теоретически безопасно, но при росте числа карт возможен краш. Рекомендовано вынести буфер в heap заранее.
