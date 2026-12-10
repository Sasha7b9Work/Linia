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
