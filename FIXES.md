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
