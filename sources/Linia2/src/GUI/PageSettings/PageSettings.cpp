// 2026/04/08 15:15:19 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "GUI/PageSettings/PageSettings.h"
#include "GUI/Controls/Sizers.h"
#include "GUI/Dialogs/TestsWindow.h"


PageSettings *PageSettings::self = nullptr;


PageSettings::PageSettings(Notebook *board) :
    PageNotebook(board, L("Настройки"))
{
    self = this;

    BoxSizerVert *sizer_main = new BoxSizerVert();

    wxFlexGridSizer *sizer_buttons = new wxFlexGridSizer(1, 3, 10, 0);
    sizer_buttons->AddGrowableCol(0);

    {
        Button *btn = new Button(this, L("Мой компьютер"));
        sizer_buttons->Add(btn, 0, wxEXPAND);
        btn->Bind(wxEVT_BUTTON, [](wxCommandEvent &)
            {

            });
    }

    {
        Button *btn = new Button(this, L("Калибровка"));
        sizer_buttons->Add(btn, 0, wxEXPAND);
        btn->Bind(wxEVT_BUTTON, [](wxCommandEvent &)
            {

            });
    }

    {
        Button *btn = new Button(this, L("Тесты"));
        sizer_buttons->Add(btn, 0, wxEXPAND);
        btn->Bind(wxEVT_BUTTON, [this](wxCommandEvent &)
            {
                TestsWindow::Open(this);
            });
    }

    sizer_main->AddSpacer(10);
    sizer_main->Add(sizer_buttons, 0, wxLEFT | wxRIGHT, 10);
    sizer_main->AddStretchSpacer(1);

    SetSizer(sizer_main);
}
