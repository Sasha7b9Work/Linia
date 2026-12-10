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

    Button *btn_computer = new Button(this, L("Мой компьютер"));
    btn_computer->Bind(wxEVT_BUTTON, [](wxCommandEvent &)
        {

        });

    Button *btn_calibration = new Button(this, L("Калибровка"));
    btn_calibration->Bind(wxEVT_BUTTON, [](wxCommandEvent &)
        {

        });

    Button *btn_tests = new Button(this, L("Тесты"));
    btn_tests->Bind(wxEVT_BUTTON, [this](wxCommandEvent &)
        {
            TestsWindow::Open(this);
        });

    Button *buttons[] = { btn_computer, btn_calibration, btn_tests };

    int width = 0;

    for (Button *btn : buttons)
    {
        int best_width = btn->GetBestSize().x;

        if (best_width > width)
        {
            width = best_width;
        }
    }

    sizer_main->AddSpacer(10);

    for (Button *btn : buttons)
    {
        btn->SetMinSize({ width, btn->GetBestSize().y });

        sizer_main->Add(btn, 0, wxLEFT | wxRIGHT | wxBOTTOM, 10);
    }

    sizer_main->AddStretchSpacer(1);

    SetSizer(sizer_main);
}
