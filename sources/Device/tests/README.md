# Модульные тесты прошивки (host-сборка)

Тесты собираются и запускаются **на ПК под MSVC**, отдельно от прошивки.
Ни STM32Cube HAL, ни Keil для этого не нужны.

Фреймворк — [doctest](https://github.com/doctest/doctest) 2.4.11 (`doctest.h`, single-header).

## Как запустить

```bash
cmake -S tests -B tests/build -A x64
cmake --build tests/build --config Debug
ctest --test-dir tests/build -C Debug --output-on-failure
```

Либо напрямую, с подробным выводом:

```bash
tests/build/Debug/device_tests.exe
tests/build/Debug/device_tests.exe --list-test-cases
tests/build/Debug/device_tests.exe -tc="RingBuffer*"
```

## Что покрыто

| Модуль | Файл тестов | Тестов | Как тестируется |
|---|---|---:|---|
| `Utils/Math` (`Bit`, `Math`) | `test_Math.cpp` | 17 | напрямую |
| `Utils/StringUtils` (`SU`) | `test_StringUtils.cpp` | 12 | напрямую |
| `Utils/RingBuffer` | `test_RingBuffer.cpp` | 9 | напрямую |
| `Utils/BufferOSDP` | `test_BufferOSDP.cpp` | 16 | напрямую |
| `Utils/Log` | `test_Log.cpp` | 7 | через мок SCPI |
| `Device/Commutator` | `test_Commutator.cpp` | 8 | через моки пинов, регистров и SCPI |

Итого: **69 тестов**, **12 558 проверок**.

## Как устроены моки

`mocks.cpp` заменяет собой `HAL_PINS.cpp`, `Chips.cpp` и транспорт SCPI —
именно эти файлы трогают регистры STM32, поэтому они **не линкуются** в тестовый бинарник.

- `Pin::Pin`, `PinIn::Init/Get/PrevState`, `PinOut::Init/Set/ToLow/ToHi`
  читают/пишут карту состояний `(порт, пин) → уровень`;
  управление — `MockHAL::SetPinState()`, `MockHAL::Reset()`.
- `Chip::Init/WriteValue/ToZero/WriteValueRAW` и `ChipREG::Get`
  записывают значения в журнал; чтение — `MockChips::Values()/LastValue()/WriteCount()`.
- `OPi5Plus::SCPI::SendString/SendFormat/Parse` складывают строки в журнал;
  чтение — `MockSCPI::AllPlain()/LastPlain()/LastRaw()/Count()`.
  `LastPlain()` снимает старший бит (его выставляет `Log::WriteLine`).

Тестовый таргет собирает **явный список** исходников, а не GLOB-ы корневого
`CMakeLists.txt`, поэтому HAL/USBD/USBH/FatFS в сборку не попадают.

## Что не покрыто и почему

| Модуль | Причина |
|---|---|
| `main.cpp` | Точка входа: бесконечный цикл, инициализация всей периферии, без выделяемой логики. |
| `Hardware/*` (HAL, VCP, Timer, USBD, USBH, FatFS) | Прямая работа с регистрами и стеком STM32; на host-сборке проверяется только на железе (HIL). |
| `Device/FPGA`, `Device/Sources`, `Device/Chips`, `Device/Channels`, `Device/ChanB/C/S`, `Device/Device` | Завязаны на GPIO/SPI/ЦАП через `Chip`/`PinOut`; мокировать пришлось бы почти весь слой HAL, ценность тестов при этом низкая. |
| `Utils/Debug` | Отладочный вывод через аппаратный USART. |
| `Utils/Memory` | **Не реализован**: `FindRegion()` всегда возвращает `nullptr`, а `Memory::Allocate()` затем разыменовывает его. `Memory::Free()` — пустая. Модуль нигде в проекте не используется. Тестировать нечего, а вызов `Allocate()` гарантированно роняет процесс. |

## Найденные дефекты

Тесты писались по фактическому поведению, поэтому выявленные проблемы
либо зафиксированы характеризующими тестами, либо задокументированы здесь.

1. **`Device/Commutator.cpp`, `PeriodicTask()` — несоответствие формата и аргумента.**
   ```cpp
   OPi5Plus::SCPI::SendFormat("PININ:%s:STATE %d", pin->name, state ? "1" : "0");
   ```
   В `%d` передаётся `const char *`. Вместо `PININ:3000V:STATE 1` в линию уходит
   мусорное число (UB). Исправление — `%s` вместо `%d`.
   В `test_Commutator.cpp` из-за этого проверяется только устойчивый префикс строки.

2. **`Utils/RingBuffer` — нет флага заполнения.**
   После ровно `CAPACITY` (1024) вызовов `Append()` без `Pop()` индексы совпадают
   и буфер считает себя пустым. Характеризующий тест:
   `RingBuffer: overflow without Pop is not detected (known limitation)`.

3. **`Utils/Memory`** — см. таблицу выше: заглушка с гарантированным разыменованием `nullptr`.

4. **`Utils/Log` — неограниченный `vsprintf`.**
   `char message[1024]` заполняется через `std::vsprintf` без контроля длины:
   сообщение длиннее 1023 символов переполнит стек. Аналогично
   `SU::LeaveTheLastOnes()` при `number > 1024` переполнит свой статический буфер.

5. **`SU::LeaveTheLastOnes` — статический буфер.**
   Результат живёт до следующего вызова с дополнением, поэтому функция
   не реентерабельна и не потокобезопасна.

## Добавление новых тестов

1. Создайте `tests/test_<Модуль>.cpp` с `#include "doctest.h"` (и `"defines.h"` перед
   заголовками проекта — они не включают его сами).
2. Добавьте файл в `add_executable(device_tests ...)` в `tests/CMakeLists.txt`.
3. Если модуль тянет HAL/GPIO — добавьте его определение в `mocks.cpp`
   и не линкуйте реальный `.cpp`.
