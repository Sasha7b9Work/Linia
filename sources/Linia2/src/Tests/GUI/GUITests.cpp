// 2026/12/11 10:00:01 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/GUI/GUITests.h"
#include "Windows/ConsoleRS232.h"
#include <thread>


namespace
{
    bool GUITest_AddLineFromThread()
    {
        if (!ConsoleRS232::self)
        {
            LOG_ERROR("Тест AddLine из потока: консоль не создана");

            return false;
        }

        const wxString marker = wxT("Строка из потока");

        const wxString before = ConsoleRS232::self->TextForTests();

        std::thread thread([marker]()
            {
                ConsoleRS232::self->AddLine(marker);
            });

        thread.join();

        // Пока GUI-поток не обработал очередь, контрол меняться не должен:
        // прямое обращение к wxTextCtrl из рабочего потока видно сразу
        if (ConsoleRS232::self->TextForTests() != before)
        {
            LOG_ERROR("AddLine изменил консоль из рабочего потока");

            return false;
        }

        // wxWindowBase скрывает этот метод как protected, вызываем реализацию обработчика событий
        ConsoleRS232::self->wxEvtHandler::ProcessPendingEvents();

        const wxString after = ConsoleRS232::self->TextForTests();

        if ((after == before) || !after.Contains(marker))
        {
            LOG_ERROR("AddLine не добавил строку после обработки событий GUI-потоком");

            return false;
        }

        return true;
    }
}


const Tests::TestGroup &GUITests::Group()
{
    static const Tests::TestGroup group
    {
        wxT("Тесты GUI"),
        {
            { wxT("AddLine из потока"), GUITest_AddLineFromThread },
        }
    };

    return group;
}

