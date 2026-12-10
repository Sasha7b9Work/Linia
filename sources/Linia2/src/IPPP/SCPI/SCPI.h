// 2025/10/23 11:43:02 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#pragma once


struct StructSCPI
{
    pchar begin;            // С этим сравниваем начало передаваемой строки
    bool (*func)(pchar);    // А эта функция вызывается в случае, если начало совпадает
    StructSCPI *handler;    // Или передаётся в эту последовательность структур
};


namespace SCPI
{
    void OnEventCallback(uint8 *, int);

    bool ApplicationTask();

    // Обрабатывает одну команду напрямую, минуя буфер приёма. Только для тестов.
    // Строка должна быть в верхнем регистре и завершаться '\0'.
    // Не подавать INFO/UPGRADE/LOG: они обращаются к GUI и логу.
    bool ProcessMessage(pchar);
}

