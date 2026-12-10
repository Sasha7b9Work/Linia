// 2026/12/10 17:05:05 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "GUI/Dialogs/TestsWindow.h"
#include "GUI/Controls/Sizers.h"
#include "Tests/TestFramework.h"
#pragma warning(push, 0)
    #include <wx/checklst.h>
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

        list_groups = new wxCheckListBox(this, wxID_ANY);

        sizer_groups->Add(list_groups, 1, wxEXPAND | wxALL, 5);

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
    list_groups->Clear();

    const std::vector<const Tests::TestGroup *> &groups = Tests::AllGroups();

    for (size_t i = 0; i < groups.size(); i++)
    {
        list_groups->Append(groups[i]->name);

        list_groups->Check((uint)i, true);
    }
}


void TestsWindow::OnEventButtonRun(wxCommandEvent &)
{
    text_results->Clear();

    const std::vector<const Tests::TestGroup *> &groups = Tests::AllGroups();

    int total = 0;
    int failed = 0;
    bool any_group = false;

    for (size_t i = 0; i < groups.size(); i++)
    {
        if (!list_groups->IsChecked((uint)i))
        {
            continue;
        }

        any_group = true;

        const Tests::TestGroup &group = *groups[i];

        text_results->AppendText(wxString::Format(L("Группа: %s\n"), group.name.ToUTF8().data()));

        for (const Tests::TestResult &result : Tests::RunGroup(group))
        {
            total++;

            if (result.passed)
            {
                text_results->AppendText(wxString::Format(L("OK — %s\n"), result.name.ToUTF8().data()));
            }
            else
            {
                failed++;

                text_results->AppendText(wxString::Format(L("ОШИБКА — %s\n"), result.name.ToUTF8().data()));

                LOG_ERROR("Тест не пройден: %s", result.name.ToUTF8().data());
            }
        }
    }

    if (!any_group)
    {
        text_results->AppendText(L("Группы не выбраны.\n"));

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

