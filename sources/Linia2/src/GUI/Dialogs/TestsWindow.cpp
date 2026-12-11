// 2026/12/10 17:05:05 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "GUI/Dialogs/TestsWindow.h"
#include "GUI/Controls/Sizers.h"
#include "Tests/TestFramework.h"
#pragma warning(push, 0)
    #include <wx/checkbox.h>
    #include <wx/collpane.h>
    #include <wx/scrolwin.h>
    #include <wx/textctrl.h>
    #include <wx/window.h>
#pragma warning(pop)


TestsWindow *TestsWindow::self = nullptr;


void TestsWindow::Open(wxWindow *parent)
{
    if (!self)
    {
        self = new TestsWindow(wxGetTopLevelParent(parent));

        self->FillGroups();

        self->CentreOnParent();
    }

    self->Show();
    self->Raise();
}


TestsWindow::TestsWindow(wxWindow *parent) :
    wxFrame(parent, wxID_ANY, L("Тесты"), wxDefaultPosition, wxSize(700, 560))
{
    SetMinSize({ 600, 450 });

    CreateControls();

    Bind(wxEVT_CLOSE_WINDOW, &TestsWindow::OnEventClose, this);
}


TestsWindow::~TestsWindow()
{
    self = nullptr;
}


void TestsWindow::CreateControls()
{
    wxBoxSizer *sizer_main = new wxBoxSizer(wxVERTICAL);

    {
        StaticBoxSizer *sizer_groups = new StaticBoxSizer(wxVERTICAL, this, L("Группы тестов"));

        scroll_groups = new wxScrolledWindow(this, wxID_ANY);

        scroll_groups->SetScrollRate(0, 10);

        sizer_groups->Add(scroll_groups, 1, wxEXPAND | wxALL, 5);

        sizer_main->Add(sizer_groups, 2, wxEXPAND | wxALL, 10);
    }

    {
        StaticBoxSizer *sizer_results = new StaticBoxSizer(wxVERTICAL, this, L("Результаты"));

        text_results = new wxTextCtrl(this, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE | wxTE_READONLY);

        sizer_results->Add(text_results, 1, wxEXPAND | wxALL, 5);

        sizer_main->Add(sizer_results, 5, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
    }

    {
        BoxSizerHor *sizer_buttons = new BoxSizerHor();

        button_run = new Button(this, L("Запустить"));
        button_run->Bind(wxEVT_BUTTON, &TestsWindow::OnEventButtonRun, this);
        sizer_buttons->AddWidget(button_run);

        button_close = new Button(this, L("Закрыть"));
        button_close->Bind(wxEVT_BUTTON, [this](wxCommandEvent &)
            {
                Close();
            });
        sizer_buttons->AddWidget(button_close);

        sizer_buttons->Finish();

        sizer_main->Add(sizer_buttons, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
    }

    SetSizer(sizer_main);
}


void TestsWindow::FillGroups()
{
    wxBoxSizer *sizer_panes = new wxBoxSizer(wxVERTICAL);

    const std::vector<const Tests::TestGroup *> &groups = Tests::AllGroups();

    groups_controls.clear();

    groups_controls.resize(groups.size());

    for (size_t i = 0; i < groups.size(); i++)
    {
        const Tests::TestGroup *group = groups[i];

        wxCollapsiblePane *pane = new wxCollapsiblePane(scroll_groups, wxID_ANY, group->name,
            wxDefaultPosition, wxDefaultSize, wxCP_NO_TLW_RESIZE);

        pane->Bind(wxEVT_COLLAPSIBLEPANE_CHANGED, [this](wxCollapsiblePaneEvent &)
            {
                scroll_groups->FitInside();

                Layout();
            });

        wxWindow *pane_window = pane->GetPane();

        wxBoxSizer *sizer_tests = new wxBoxSizer(wxVERTICAL);

        GroupControls &controls = groups_controls[i];

        controls.all = new wxCheckBox(pane_window, wxID_ANY, L("Выбрать все проверки"));

        controls.all->SetValue(true);

        controls.all->Bind(wxEVT_CHECKBOX, [this, i](wxCommandEvent &)
            {
                GroupControls &group_controls = groups_controls[i];

                for (wxCheckBox *check : group_controls.tests)
                {
                    check->SetValue(group_controls.all->GetValue());
                }
            });

        sizer_tests->Add(controls.all, 0, wxALL, 4);

        controls.tests.reserve(group->tests.size());

        for (const Tests::TestCase &test : group->tests)
        {
            wxCheckBox *check = new wxCheckBox(pane_window, wxID_ANY, test.name);

            check->SetValue(true);

            check->Bind(wxEVT_CHECKBOX, [this, i](wxCommandEvent &)
                {
                    GroupControls &group_controls = groups_controls[i];

                    bool all_checked = true;

                    for (wxCheckBox *test_check : group_controls.tests)
                    {
                        if (!test_check->GetValue())
                        {
                            all_checked = false;

                            break;
                        }
                    }

                    group_controls.all->SetValue(all_checked);
                });

            controls.tests.push_back(check);

            sizer_tests->Add(check, 0, wxLEFT | wxRIGHT | wxBOTTOM, 4);
        }

        pane_window->SetSizer(sizer_tests);

        sizer_tests->SetSizeHints(pane_window);

        sizer_panes->Add(pane, 0, wxEXPAND | wxALL, 2);
    }

    scroll_groups->SetSizer(sizer_panes);

    scroll_groups->FitInside();
}


void TestsWindow::OnEventButtonRun(wxCommandEvent &)
{
    text_results->Clear();

    const std::vector<const Tests::TestGroup *> &groups = Tests::AllGroups();

    int total = 0;
    int failed = 0;

    for (size_t i = 0; i < groups.size(); i++)
    {
        const Tests::TestGroup &group = *groups[i];

        const GroupControls &controls = groups_controls[i];

        bool group_printed = false;

        for (size_t j = 0; j < group.tests.size(); j++)
        {
            if (!controls.tests[j]->GetValue())
            {
                continue;
            }

            if (!group_printed)
            {
                text_results->AppendText(wxString::Format(L("Группа: %s\n"), group.name.wc_str()));

                group_printed = true;
            }

            const Tests::TestCase &test = group.tests[j];

            const bool passed = test.function ? test.function() : false;

            total++;

            if (passed)
            {
                text_results->AppendText(wxString::Format(L("OK — %s\n"), test.name.wc_str()));
            }
            else
            {
                failed++;

                text_results->AppendText(wxString::Format(L("ОШИБКА — %s\n"), test.name.wc_str()));

                LOG_ERROR("Тест не пройден: %s", test.name.ToUTF8().data());
            }
        }
    }

    if (!total)
    {
        text_results->AppendText(L("Проверки не выбраны.\n"));

        return;
    }

    text_results->AppendText(wxString::Format(L("\nИтог: успешно %d, ошибок %d, всего %d.\n"), total - failed, failed, total));

    if (failed)
    {
        LOG_ERROR("Тестов провалено: %d из %d", failed, total);
    }
    else
    {
        LOG_WRITE("Все тесты пройдены: %d", total);
    }
}


void TestsWindow::OnEventClose(wxCloseEvent &event)
{
    Show(false);

    event.Veto();
}

