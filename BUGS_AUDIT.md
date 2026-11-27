# Аудит багов — Linia2

Дата аудита: 27.11.2026
Область: `sources/Linia2/src/` (C++, wxWidgets, pthreads)
Платформы: Linux / Windows

Документ самодостаточный: новая сессия может работать только с ним, без повторного
анализа исходников. Все ссылки — `путь:строка` относительно `sources/Linia2/src/`.

---

## 1. Существенные (6-8/10)

### 1. 🔴 `Utils/Log.cpp:136,155,174,208` — `vsprintf` без проверки размера буфера (9/10)

```cpp
char message[1024];
std::va_list args;
va_start(args, format);
std::vsprintf(message, format, args);  // переполнение стека при >1024 байтах
```

**Файлы:** `Utils/Log.cpp:136` (`Error`), `:155` (`ErrorTrace`), `:174` (`Write`), `:208` (`WriteTrace`).
Также: `IPPP/Real/RealDevice.cpp:95`, `IPPP/Emulator/EmulatorDevice.cpp:60`.

`vsprintf` НЕ проверяет размер буфера 1024 байт. Если форматированная строка + аргументы превышают лимит — происходит переполнение стека, что ведёт к crash или RCE.

**Исправление:** заменить все 6 вызовов на `vsnprintf(message, sizeof(message), format, args)`.

---

### 2. 🟡 `Communicator/ComPort/rs232.cpp:327-348` — `close()` перед `flock()` на Linux (8/10)

```cpp
void RS232_CloseComport(int comport_number)
{
    ioctl(Cport[n], TIOCMGET, &status);        // строка 331
    status &= ~TIOCM_DTR;                      // строка 336
    ioctl(Cport[n], TIOCMSET, &status);        // строка 339
    tcsetattr(Cport[n], ...);                  // строка 344
    close(Cport[n]);                           // строка 345 ← ЗАКРЫТИЕ
    flock(Cport[n], LOCK_UN);                  // строка 347 ← USE-AFTER-CLOSE
}
```

Дескриптор закрывается (строка 345), потом разблокируется (строка 347). Разблокировка по закрытому fd — неопределённое поведение. Порядок операций должен быть:
`ioctl → tcsetattr → flock(LOCK_UN) → close()`.

Этот же паттерн найден в `BUGS_AUDIT_example.md` для проекта CIC (`rs232.cpp:464-467`) — аналогичная проблема.

**Исправление:** переставить `flock(LOCK_UN)` ДО `close()`.

---

### 3. 🟠 `Communicator/UART/UART.cpp:41,132,328` — гонка данных на `need_stop_reading` (7/10)

```cpp
// UART.cpp:41
static bool need_stop_reading = false;  // plain bool, не atomic

// UART.cpp:328 — ReaderThreadFunc
while (!need_stop_reading) {   // чтение без синхронизации
    ...
    select(fd + 1, ...);
    read(fd, buffer, sizeof(buffer));
}

// UART.cpp:132 — Close
need_stop_reading = true;             // запись без атомарности
pthread_join(id_thread, nullptr);     // поток мог читать fd до этого
```

`need_stop_reading` — plain `bool`, читаемый из потока чтения и записываемый из GUI-потока. Это data race по стандартам C++ (undefined behavior). Кроме того, `Close()` устанавливает флаг, делает `pthread_join`, но затем продолжает работать с `fd` (строки 139-147) — потенциально после того как поток чтения уже завершён, однако `read()` внутри потока может обращаться к тому же fd параллельно.

**Исправление:** объявить как `static std::atomic<bool> need_stop_reading;`. Убедиться, что fd закрывается строго после `pthread_join`.

---

### 4. 🟠 `Utils/Log.cpp:222-247` — `static char buffer[1024]` в `LeaveTheLastOnes` (7/10)

```cpp
pchar SU::LeaveTheLastOnes(pchar in, int number)
{
    static char buffer[1024];

    // ... заполнение ...
    return buffer;  // возвращает указатель на статический буфер
}
```

Вызывается внутри `Log::Error()` и `Log::Write()` — обе функции удерживают `std::lock_guard<std::mutex>`. Поскольку метод вызывается внутри строки форматирования (например `wxString::Format("... %s : %s", ..., SU::LeaveTheLastOnes(...))`), вложенный макрос `LOG_ERROR()` вызовет `LeaveTheLastOnes` → `Error()` → повторную попытку захватить тот же mutex → dead lock.

`std::lock_guard` не реентерабельный — повторный захват приводит к deadlock (на Pthreads: `EDEADLK`).

**Исправление:** убрать `static char buffer[]`, использовать локальный буфер размером `number` на стеке каждого вызывающего.

---

## 2. Мелкие (2-4/10)

| Файл:строка | Суть | Исправлено? |
|---|---|---|
| `Application.cpp:188-219` | мьютекс в таймере защищает только чтение `g_signal_received`; `IDevice::impl->ApplicationTask()` и `Log::PeriodicTask()` вызываются БЕЗ блокировки на Windows. На Linux тоже: если таймер прерывается повторно пока лок держится — следующий тик тихо пропадает, что маскирует пропуски PeriodicTask/ApplicationTask. | ⚠️ пока нет |
| `Communicator/ClientHTTP/ClientHTTP.cpp:33` | В деструкторе `running = false` ставится без `memory_order_release`, а вордthread читает его без `memory_order_acquire`. Потенциально воркертред увидит старый `running == true` и зациклится. Хоть `running` — `std::atomic<bool>`, ordering не задан (по умолчанию sequenced, но завязка «деструктор → воркер» зависит от порядка операций). | ⚠️ пока нет |
| `Communicator/ComPort/rs232.cpp:517` | `char mode_str[128]` используется с `strcpy`/`strcat`. Текущие вызовы (`"8N1"` или 3-байтный mode) помещаются в 128 байт (~76 макс.), но код не гарантирует этого — любой будущий вызов с длинным baudrate string + flowctrl может переполнить. Отсутствие defensive-проверок. | ⚠️ пока нет |
| `Data/Data.cpp` | Проверить наличие аналогичных `vsprintf`-паттернов. Если их нет — удалить этот пункт. | — |

---

## 3. Проверено и НЕ является багом (не переоткрывать)

- **`ClientHTTP::~ClientHTTP()`** (`ClientHTTP.cpp:31-39`) — деструктор корректно выставляет `running = false`, уведомляет `queue_cv` и делает `worker.join()`. Нет use-after-free при разрушении объекта. `loggerHTTP` в `Application.h:19` — член класса, разрушается AFTER `Exit()` завершает логику — порядок безопасен.

- **`RS232_OpenComport` mode_str[128]** (`rs232.cpp:517`) — максимальная длина формируемой строки `~76` символов (`baud=3000000` + `data=8` + `parity=n` + `stop=2` + `xon=off...`), всё помещается в 128 байт. Вызывающие коды передают фиксированный `"8N1"` или валидный 3-байтный mode. Риск latent, но не exploitable.

- **`wxPopupTransientWindowBase::Destroy()` при двойном вызове** — в wxWidgets 3.x защищён флагом `IsScheduledForDestruction`.

- **`ConsoleRS232::AddLine`** — корректно отвязывает не-GUI вызовы через очередь под мьютексом + `wxQueueEvent`.

---

## 4. Порядок исправления

Критичность убывает:

1. 🔴 `Utils/Log.cpp:136,155,174,208` — заменить `vsprintf` на `vsnprintf`
2. 🔴 `IPPP/Real/RealDevice.cpp:95` и `IPPP/Emulator/EmulatorDevice.cpp:60` — аналогично
3. 🟡 `rs232.cpp:327-348` — исправить порядок `flock` → `close`
4. 🟠 `UART.cpp:41` — `bool` → `std::atomic<bool>`
5. 🟠 `Utils/Log.cpp:222` — убрать `static char buffer[]`

---

## 5. Карта файлов, где искать

```
Utils/Log.cpp                   логирование, vsprintf, LeaveTheLastOnes, static buffer
Communicator/ComPort/rs232.cpp  обёртка COM-порта (RS232_*), открытие/закрытие
Communicator/ComPort/ComPort.cpp  логика автоподключения COM-портов
Communicator/UART/UART.cpp      потоки чтения/записи UART, pthreads
Communicator/ClientHTTP/*.cpp   HTTP-клиент для удалённого логирования
Application.cpp                 точка входа, таймер 10мс, глобальные состояния
IPPP/*/ *.cpp                   драйверы устройств, также используют vsprintf
GUI/Controls/*.cpp              контролы wxWidgets
Data/*.cpp                       типы данных Data/I/U
defines.h/cpp                    глобальные определения и константы
```
