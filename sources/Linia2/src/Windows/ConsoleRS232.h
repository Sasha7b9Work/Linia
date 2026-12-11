// (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#pragma once 
#include "Utils/String.h"
#pragma warning(push, 0)
    #include <wx/frame.h>
#pragma warning(pop)


class wxTextCtrl;


class ConsoleRS232 : public wxFrame
{
public:

    static void Create();
    virtual ~ConsoleRS232();

    static ConsoleRS232 *self;

    void SwitchVisibility();

    void AddLine(const wxString &line);

    // Только для тестов: текущее содержимое окна консоли
    wxString TextForTests() const;

private:

    ConsoleRS232(wxFrame *parent);

    void OnSize(wxSizeEvent &);
    void OnEnterKey(wxCommandEvent &);
    void OnTextControlKeyDown(wxKeyEvent &);
    void OnClose(wxCloseEvent &);

    class History
    {
    public:
        void Add(const wxString &text);
        wxString Next();
        wxString Prev();

    private:
        std::vector<wxString> history;
        uint64 position = 1;
    };

    History history;

    wxTextCtrl *text = nullptr;
    wxTextCtrl *line = nullptr;
};
