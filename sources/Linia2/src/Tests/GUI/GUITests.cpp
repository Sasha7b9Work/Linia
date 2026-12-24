// 2026/12/11 10:00:01 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/GUI/GUITests.h"
#include "Windows/ConsoleRS232.h"
#include "GUI/PageTests/PanelViewTest.h"
#include "GUI/PageSettings/PageSettings.h"
#include "GUI/PageMeasures/PageMeasures.h"
#include "GUI/PageTests/PageTests.h"
#include "GUI/PageDebug/PageDebug.h"
#pragma warning(push, 0)
    #include <wx/app.h>
#pragma warning(pop)
#include <thread>


namespace
{
    bool GUITest_StartupSinglePage()
    {
        if (!PageSettings::self || !PageMeasures::self || !PageTests::self || !PageDebug::self)
        {
            LOG_ERROR("Тест стартовой страницы: страницы не созданы");

            return false;
        }

        wxTheApp->ProcessPendingEvents();

        const bool passed = PageSettings::self->IsShown() &&
                            !PageMeasures::self->IsShown() &&
                            !PageTests::self->IsShown() &&
                            !PageDebug::self->IsShown();

        if (!passed)
        {
            LOG_ERROR("Тест стартовой страницы: показаны страницы: Настройки=%d Измерения=%d Тесты=%d Отладка=%d",
                PageSettings::self->IsShown(), PageMeasures::self->IsShown(),
                PageTests::self->IsShown(), PageDebug::self->IsShown());
        }

        return passed;
    }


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
            { wxT("Стартовая страница"), GUITest_StartupSinglePage,
                wxT("На старте видна только страница «Настройки», остальные скрыты") },
            { wxT("AddLine из потока"), GUITest_AddLineFromThread,
                wxT("AddLine из рабочего потока не изменяет консоль напрямую") },
            { wxT("Тест с неизвестным УГО"), GUITest_UnsupportedUGO,
                wxT("Неизвестный тип УГО не создаёт объект OStT и не вызывает падения") },
        }
    };

    return group;
}

