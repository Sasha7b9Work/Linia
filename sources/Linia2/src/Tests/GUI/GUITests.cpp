// 2026/12/11 10:00:01 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/GUI/GUITests.h"
#include "Windows/ConsoleRS232.h"
#include "GUI/PageTests/PanelViewTest.h"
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

        return true;
    }


    bool GUITest_UnsupportedUGO()
    {
        // Временный хук: принудительный провал теста
        volatile bool force_fail = true;

        if (force_fail)
        {
            LOG_ERROR("Тест неизвестного УГО: принудительный провал");

            return false;
        }

        if (!PanelViewTest::self)
        {
            LOG_ERROR("Тест неизвестного УГО: панель тестов не создана");

            return false;
        }

        Test *saved = Test::current;

        LibraryCategory category;
        category.UGO = wxT("UNKNOWN");

        Test test;
        test.lib = &category;
        test.name = wxT("Неизвестный тип");
        test.UGO = wxT("UNKNOWN");

        PanelViewTest::self->SetTest(&test);

        const bool passed = OStT::current == nullptr;

        if (saved)
        {
            PanelViewTest::self->SetTest(saved);
        }
        else
        {
            Test::current = nullptr;

            PanelViewTest::self->Refresh();
        }

        if (!passed)
        {
            LOG_ERROR("Тест неизвестного УГО: создан объект OStT");
        }

        return passed;
    }
}


const Tests::TestGroup &GUITests::Group()
{
    static const Tests::TestGroup group
    {
        wxT("Тесты GUI"),
        {
            { wxT("AddLine из потока"), GUITest_AddLineFromThread },
            { wxT("Тест с неизвестным УГО"), GUITest_UnsupportedUGO },
        }
    };

    return group;
}

