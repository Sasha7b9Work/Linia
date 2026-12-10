// 2026/12/10 17:05:04 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#pragma once
#include "GUI/Controls/Button.h"
#pragma warning(push, 0)
    #include <wx/frame.h>
#pragma warning(pop)


class wxCheckListBox;
class wxTextCtrl;


class TestsWindow : public wxFrame
{
public:

    static void Open(wxWindow *parent);

    virtual ~TestsWindow();

private:

    explicit TestsWindow(wxWindow *parent);

    void CreateControls();
    void FillGroups();
    void OnEventButtonRun(wxCommandEvent &);
    void OnEventClose(wxCloseEvent &);

    static TestsWindow *self;

    wxCheckListBox *list_groups = nullptr;
    wxTextCtrl *text_results = nullptr;
    Button *button_run = nullptr;
    Button *button_close = nullptr;
};

