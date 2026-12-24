// 2026/12/11 10:00:01 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/GUI/GUITests.h"
#include "Windows/ConsoleRS232.h"
#include "GUI/PageTests/PanelViewTest.h"
#include "GUI/PageSettings/PageSettings.h"
#include "GUI/PageMeasures/PageMeasures.h"
#include "GUI/PageTests/PageTests.h"
#include "GUI/PageDebug/PageDebug.h"
#include "GUI/PageDebug/Notebook/PageChannelS.h"
#include "GUI/Controls/ControlDataFPGA.h"
#include "GUI/Controls/Knob.h"
#include "MainWindow.h"
#include "Settings/Settings.h"
#include "Settings/Configurator.h"
#include "Utils/GlobalFunctions.h"
#include "Utils/Log.h"
#pragma warning(push, 0)
    #include <wx/app.h>
    #include <wx/frame.h>
    #include <wx/filefn.h>
#pragma warning(pop)
#ifdef _WIN32
    #include <float.h>
#endif
#include <thread>


namespace
{
    class TestKnob : public KnobWidget
    {
    public:

        using KnobWidget::KnobWidget;

        void WarpPointer(int, int) override { }
    };


    void KnobDrag(TestKnob &knob, int dy)
    {
        wxMouseEvent down(wxEVT_LEFT_DOWN);
        down.SetPosition({ 10, 10 });
        down.SetLeftDown(true);
        knob.ProcessWindowEvent(down);

        wxMouseEvent move(wxEVT_MOTION);
        move.SetPosition({ 10, 10 + dy });
        move.SetLeftDown(true);
        knob.ProcessWindowEvent(move);

        wxMouseEvent up(wxEVT_LEFT_UP);
        up.SetPosition({ 10, 10 + dy });
        knob.ProcessWindowEvent(up);
    }


    bool GUITest_KnobDeltaReset()
    {
        wxFrame *frame = new wxFrame(nullptr, wxID_ANY, wxT("Тест ручки"));

        TestKnob *knob1 = new TestKnob(frame, 0, 100, 50);
        TestKnob *knob2 = new TestKnob(frame, 0, 100, 50);

        KnobDrag(*knob1, 25);

        KnobDrag(*knob2, 30);

        KnobDrag(*knob1, 30);

        const int value1 = knob1->GetValue();
        const int value2 = knob2->GetValue();

        frame->Destroy();

        if (value1 != 50 || value2 != 50)
        {
            LOG_ERROR("Тест ручки: значения %d и %d после перетаскивания, ожидалось 50 и 50",
                value1, value2);

            return false;
        }

        return true;
    }

    bool GUITest_StartupSinglePage()
    {
        if (!PageSettings::self || !PageMeasures::self || !PageTests::self || !PageDebug::self)
        {
            LOG_ERROR("Тест стартовой страницы: страницы не созданы");

            return false;
        }

        wxTheApp->ProcessPendingEvents();

        PageNotebook *pages[] =
        {
            PageSettings::self,
            PageMeasures::self,
            PageTests::self,
            PageDebug::self
        };

        const int count = (int)(sizeof(pages) / sizeof(pages[0]));

        int expected = SET_GUI_CURRENT_PANEL->GetInt();

        if (expected < 0)
        {
            expected = 0;
        }
        else if (expected >= count)
        {
            expected = count - 1;
        }

        int shown_count = 0;
        int shown_index = -1;

        for (int i = 0; i < count; i++)
        {
            if (pages[i]->IsShown())
            {
                shown_count++;

                shown_index = i;
            }
        }

        const bool passed = (shown_count == 1) && (shown_index == expected);

        if (!passed)
        {
            LOG_ERROR("Тест стартовой страницы: показано страниц %d, индекс %d, ожидался %d",
                shown_count, shown_index, expected);
        }

        return passed;
    }


    bool GUITest_PageMeasuresEntities()
    {
        if (!PageMeasures::self)
        {
            LOG_ERROR("Тест кривых эмулятора: страница измерений не создана");

            return false;
        }

        const size_t count = PageMeasures::self->entities.size();

        if (count != 10)
        {
            LOG_ERROR("Тест кривых эмулятора: создано %d кривых вместо 10", (int)count);

            return false;
        }

        return true;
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


    bool GUITest_FontFromConfig()
    {
        if (!MainWindow::self)
        {
            LOG_ERROR("Тест шрифта: главное окно не создано");

            return false;
        }

        const wxFont savedFont = MainWindow::self->GetFont();

        const wxString path = wxString::FromUTF8(GF::GetFullPath("linia_font_test.conf").c_str());

        if (wxFileExists(path))
        {
            wxRemoveFile(path);
        }

        Config::SetFile(path);
        Config::WriteInt("font_point_size", 17);

        MainWindow::self->TuneFont();

        const wxSize actual = MainWindow::self->GetFont().GetPixelSize();

        wxFont probe;
        probe.SetPointSize(17);
        const wxSize expected = probe.GetPixelSize();

        Config::SetFile("");
        MainWindow::self->SetFont(savedFont);

        if (wxFileExists(path))
        {
            wxRemoveFile(path);
        }

        if (actual != expected)
        {
            LOG_ERROR("Тест шрифта: размер %dx%d, ожидался %dx%d",
                actual.x, actual.y, expected.x, expected.y);

            return false;
        }

        return true;
    }


    bool GUITest_LogWithoutConsole()
    {
        ConsoleRS232 *saved = ConsoleRS232::self;

        ConsoleRS232::self = nullptr;

        Log::Error(__FILE__, __LINE__, "Проверка ошибки без консоли");
        Log::ErrorTrace(__FILE__, __LINE__, __FUNCTION__, "Проверка трассировки без консоли");

        ConsoleRS232::self = saved;

        return true;
    }


#if defined(_WIN32)

    bool DrawRaisesException(ControlDataFPGA *control)
    {
        bool raised = false;

        __try
        {
            control->Draw();
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            raised = true;
        }

        return raised;
    }

#endif


    ToggleButton *FindToggleButton(wxWindow *root)
    {
        for (wxWindow *child : root->GetChildren())
        {
            if (ToggleButton *button = dynamic_cast<ToggleButton *>(child))
            {
                return button;
            }

            if (ToggleButton *button = FindToggleButton(child))
            {
                return button;
            }
        }

        return nullptr;
    }


    bool GUITest_ControlDataFPGAAutoScale()
    {
        wxFrame *frame = new wxFrame(nullptr, wxID_ANY, wxT("Тест графика"));
        wxStaticText *label = new wxStaticText(frame, wxID_ANY, wxEmptyString);
        ControlDataFPGA *control = new ControlDataFPGA(frame, label);

        ToggleButton *scale = FindToggleButton(control);

        if (!scale)
        {
            frame->Destroy();

            LOG_ERROR("Тест графика: кнопка авто-масштаба не найдена");

            return false;
        }

        int data[POINTS_IN_SAMPLE_ADC] = {};

        control->SetData(data);

        scale->SetValue(true);

        wxCommandEvent event(wxEVT_TOGGLEBUTTON, scale->GetId());
        event.SetEventObject(scale);
        scale->ProcessWindowEvent(event);

        bool raised = false;

#if defined(_WIN32)
        unsigned int old_control = 0;

        _controlfp_s(&old_control, 0, _EM_INVALID);

        raised = DrawRaisesException(control);

        _controlfp_s(&old_control, old_control, _EM_INVALID);
#endif

        frame->Destroy();

        if (raised)
        {
            LOG_ERROR("Тест графика: авто-масштаб постоянного сигнала вызвал исключение");

            return false;
        }

        return true;
    }


    bool GUITest_Register32Bit()
    {
        if (!PageChannelS::self)
        {
            LOG_ERROR("Тест 32-разрядного регистра: страница не создана");

            return false;
        }

        Register *reg32 = nullptr;

        for (wxWindow *child : PageChannelS::self->GetChildren())
        {
            if (Register *reg = dynamic_cast<Register *>(child))
            {
                if (reg->GetBitDepth() == 32)
                {
                    reg32 = reg;

                    break;
                }
            }
        }

        if (!reg32)
        {
            LOG_ERROR("Тест 32-разрядного регистра: регистр не найден");

            return false;
        }

        const uint old_value = reg32->GetValueFromBits(0, 32);

        reg32->SetValue(0x80000001u);

        const uint actual = reg32->GetValueFromBits(0, 32);

        reg32->SetValue(old_value);

        if (actual != 0x80000001u)
        {
            LOG_ERROR("Тест 32-разрядного регистра: получено 0x%08X", actual);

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
            { wxT("Стартовая страница"), GUITest_StartupSinglePage,
                wxT("На старте показана только страница, выбранная в конфигурации") },
            { wxT("Кривые эмулятора"), GUITest_PageMeasuresEntities,
                wxT("Для эмулятора создаётся ровно 10 кривых, без дублирования") },
            { wxT("AddLine из потока"), GUITest_AddLineFromThread,
                wxT("AddLine из рабочего потока не изменяет консоль напрямую") },
            { wxT("Тест с неизвестным УГО"), GUITest_UnsupportedUGO,
                wxT("Неизвестный тип УГО не создаёт объект OStT и не вызывает падения") },
            { wxT("Сброс delta ручки"), GUITest_KnobDeltaReset,
                wxT("Перетаскивание разных ручек не накапливает общую delta") },
            { wxT("Шрифт из конфигурации"), GUITest_FontFromConfig,
                wxT("Размер шрифта главного окна берётся из конфигурации") },
            { wxT("Лог без консоли"), GUITest_LogWithoutConsole,
                wxT("Логирование ошибок не падает без окна консоли") },
            { wxT("Авто-масштаб графика"), GUITest_ControlDataFPGAAutoScale,
                wxT("Авто-масштаб постоянного сигнала не делит на ноль") },
            { wxT("Регистр 32 бита"), GUITest_Register32Bit,
                wxT("Установка и чтение старшего бита 32-разрядного регистра") },
        }
    };

    return group;
}

