// 2026/12/10 17:05:04 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#pragma once
#include "GUI/Controls/Button.h"
#include <vector>
#pragma warning(push, 0)
    #include <wx/frame.h>
#pragma warning(pop)


class wxCheckBox;
class wxScrolledWindow;
class wxTextCtrl;


class TestsWindow : public wxFrame
{
public:

    static void Open(wxWindow *parent);

    virtual ~TestsWindow();

private:

    explicit TestsWindow(wxWindow *parent);

    struct GroupControls
    {
        wxCheckBox *all = nullptr;
        std::vector<wxCheckBox *> tests;
    };

    void CreateControls();
    void FillGroups();
    void OnEventButtonRun(wxCommandEvent &);
    void OnEventClose(wxCloseEvent &);

    static TestsWindow *self;

    wxScrolledWindow *scroll_groups = nullptr;
    std::vector<GroupControls> groups_controls;
    wxTextCtrl *text_results = nullptr;
    Button *button_run = nullptr;
    Button *button_close = nullptr;
};

