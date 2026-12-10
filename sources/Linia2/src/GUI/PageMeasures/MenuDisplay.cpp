// 2026/03/13 16:31:27 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "GUI/PageMeasures/MenuDisplay.h"
#include "GUI/PageMeasures/Grid/Grid.h"
#include "GUI/PageMeasures/PageMeasures.h"
#include "MainWindow.h"
#include "Settings/Settings.h"
#include "GUI/PageMeasures/Graphics/AutoCursors.h"
#include "GUI/PageMeasures/Graphics/GraphMeasure.h"
#pragma warning(push, 0)
#include <wx/colourdata.h>
#include <wx/colordlg.h>
#pragma warning(pop)


MenuDisplay::MenuDisplay() : wxMenu()
{
    AutoCursors::self->Ban();

    Bind(wxEVT_MENU, &MenuDisplay::OnResetZeroGrid, this, (Append(wxID_ANY, L("Сброс")))->GetId());

    wxMenuItem *item = AppendCheckItem(wxID_ANY, L("Полный экран"));
    Bind(wxEVT_MENU, &MenuDisplay::OnFullScreen, this, item->GetId());
    Check(item->GetId(), PageMeasures::self->full_screen);

    AppendSeparator();

    AppendMenuTrack();

    AppendMenuFacade();

    AppendSeparator();

//    Bind(wxEVT_MENU, &MenuDisplay::OnSaveGraphic, this, (Append(wxID_ANY, "Сохранить график"))->GetId());
//    Bind(wxEVT_MENU, &MenuDisplay::OnResetGraphic, this, (Append(wxID_ANY, "Сбросить график"))->GetId());
}


MenuDisplay::~MenuDisplay()
{
    AutoCursors::self->Allow();
}


void MenuDisplay::AppendMenuTrack()
{
    wxMenu *subMenu = new wxMenu();

    trackX = subMenu->AppendCheckItem(wxID_ANY, L("По X"));
    Bind(wxEVT_MENU, &MenuDisplay::OnTrack, this, trackX->GetId());
//    subMenu->Check(trackX->GetId(), TheWindowCursors->chbTrackX->IsChecked());

    trackY = subMenu->AppendCheckItem(wxID_ANY, L("По Y"));
    Bind(wxEVT_MENU, &MenuDisplay::OnTrack, this, trackY->GetId());
//    subMenu->Check(trackY->GetId(), TheWindowCursors->chbTrackY->IsChecked());

    trackMouse = subMenu->AppendCheckItem(wxID_ANY, L("Указатель мыши"));
    Bind(wxEVT_MENU, &MenuDisplay::OnTrack, this, trackMouse->GetId());
//    subMenu->Check(trackMouse->GetId(), TheWindowCursors->chbTrackMouse->IsChecked());

    AppendSubMenu(subMenu, L("Отслеживать"));
}


void MenuDisplay::AppendMenuFacade()
{
    wxMenu *subFacade = new wxMenu();

    {
        // Настройка цветов

        wxMenuItem *item = nullptr;
        StructColor str_color;

#define APPEND_COLOR(title, value_color, func)                                 \
        item = subColors->Append(wxID_ANY, title);                             \
        Bind(wxEVT_MENU, &MenuDisplay::OnColor, this, item->GetId());          \
        str_color = { value_color->GetValueUInt(), func };                     \
        colors[item->GetId()] = str_color;

        wxMenu *subColors = new wxMenu();

        APPEND_COLOR(L("Фон"), SET_GUI_COLOR_BACKGROUND, nullptr);
        APPEND_COLOR(L("Сетка"), SET_GUI_COLOR_GRID, nullptr);
        APPEND_COLOR(L("Шрифт"), SET_GUI_COLOR_FONT, nullptr);
        APPEND_COLOR(L("Кривая"), SET_GUI_COLOR_CURVE, OnColorCurve);
        APPEND_COLOR(L("Ссылка"), SET_GUI_COLOR_LINK, nullptr);
        APPEND_COLOR(L("Секущая"), SET_GUI_COLOR_SECANT, nullptr);
        subColors->AppendSeparator();
//        APPEND_COLOR(L("Сбросить"), nullptr, nullptr);

        subFacade->AppendSubMenu(subColors, L("Цвета"));
    }

    {
        wxMenuItem *item = nullptr;

#define APPEND_SIZE(title)                                                  \
        item = subSize->AppendRadioItem(wxID_ANY, title);                   \
        Bind(wxEVT_MENU, &MenuDisplay::OnSizePoint, this, item->GetId());

        wxMenu *subSize = new wxMenu();

        APPEND_SIZE(L("Откл"));
        APPEND_SIZE("2");
        APPEND_SIZE("3");
        APPEND_SIZE("4");
        APPEND_SIZE("5");

        subFacade->AppendSubMenu(subSize, L("Размер точки"));

        for (auto it = subSize->GetMenuItems().begin(); it != subSize->GetMenuItems().end(); ++it)
        {
            item = *it;

            int size = 0;

            item->GetItemLabelText().ToInt(&size);

            if (size == SET_GUI_SIZE_POINT->GetInt())
            {
                item->Check(true);
            }
        }
    }

    AppendSubMenu(subFacade, L("Внешний вид"));
}


void MenuDisplay::OnResetZeroGrid(wxCommandEvent &)
{
    IGrid::self->Reset();
}


void MenuDisplay::OnFullScreen(wxCommandEvent &event)
{
    MainWindow::self->SetMode(event.IsChecked() ? ModeMainWindow::FullGraph : ModeMainWindow::Standard);

    IGrid::self->ResetCenter();

    PageMeasures::self->Refresh();
}


void MenuDisplay::OnTrack(wxCommandEvent &event)
{
    int id = event.GetId();
//    bool check = event.IsChecked();

    if (event.GetId() == trackX->GetId())
    {
//        TheWindowCursors->chbTrackX->SetNewValue(check);
    }
    else if(id == trackY->GetId())
    {
//        TheWindowCursors->chbTrackY->SetNewValue(check);
    }
    else if (id == trackMouse->GetId())
    {
//        TheWindowCursors->chbTrackMouse->SetNewValue(check);
    }
}


void MenuDisplay::OnColor(wxCommandEvent &event)
{
    auto SetColor = [](const wxString &title, wxColour &color) -> bool
        {
            wxColourData colourData;
            colourData.SetChooseFull(true);

            wxColourDialog dialog(PageMeasures::self , &colourData);

            dialog.SetTitle(wxString(L("Цвет ")) + title);

            if (dialog.ShowModal() == wxID_OK)
            {
                color = dialog.GetColourData().GetColour();

                return true;
            }

            return false;
        };

    wxMenuItem *item = FindItem(event.GetId());

    if (item)
    {
        wxColour color;

        auto elem = colors.find(event.GetId());

        if (elem != colors.end())
        {
            if (elem->second.set)
            {
                if (SetColor(item->GetItemLabel(), color))
                {
                    elem->second.set->Set(color.GetRGB());

                    if (elem->second.func)
                    {
                        elem->second.func();
                    }
                }
            }
            else                            // Сбросить
            {
                for (auto col : colors)
                {
                    if (col.second.set)
                    {
                        col.second.set->Reset();
                        OnColorCurve();
                    }
                }
            }
        }

    }
}


void MenuDisplay::OnSizePoint(wxCommandEvent &event)
{
    wxMenuItem *item = FindItem(event.GetId());

    if (item)
    {
        wxString title = item->GetItemLabelText();

        int value = 0;

        title.ToInt(&value, 10);

        SET_GUI_SIZE_POINT->Set(value);

        PageMeasures::self->Refresh();
    }
}


void MenuDisplay::OnSaveGraphic(wxCommandEvent &)
{

}


void MenuDisplay::OnResetGraphic(wxCommandEvent &)
{

}


void MenuDisplay::OnColorCurve()
{
    for (auto elem : PageMeasures::self->entities)
    {
        elem->SetColor(SET_GUI_COLOR_CURVE->GetUInt());
    }
}
