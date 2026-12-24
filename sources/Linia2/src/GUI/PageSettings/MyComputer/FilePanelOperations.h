#pragma once
#include "GUI/PageSettings/MyComputer/ClipboardManager.h"
#include "GUI/PageSettings/MyComputer/FileOperations.h"
#include "GUI/PageSettings/MyComputer/UndoManager.h"
#pragma warning(push, 0)
    #include <wx/event.h>
#pragma warning(pop)


class FilePanel;


class FilePanelOperations
{
public:
    struct FTPTransferPaths
    {
        wxString source;
        wxString destination;
        bool sameLocation;
    };

    explicit FilePanelOperations(FilePanel *);

    // Строит абсолютные пути пересылки между FTP-серверами и проверяет, совпадают ли источник и приёмник
    static FTPTransferPaths MakeFTPTransferPaths(const wxString &srcHost, const wxString &srcDir,
                                                 const wxString &destHost, const wxString &destDir,
                                                 const wxString &filename);

    // Отмена перемещения: возвращает файлы и папки из destPath в sourcePath
    static FileOperationResult UndoMove(const FileOperation &, wxWindow *parent = nullptr);

    void HandleCopyOperation(wxCommandEvent &);
    void HandleMoveOperation(wxCommandEvent &);
    void HandlePasteOperation(wxCommandEvent &);
    void HandlePasteOperationToTarget(FilePanel *targetPanel);
    void HandleFTPPasteOperation(const ClipboardManager::ClipboardData &, FilePanel *destPanel, bool fromFTP, bool toFTP);
    void HandleDeleteOperation(wxCommandEvent &);
    void HandleCreateFolder(wxCommandEvent &);
    void HandleRefresh(wxCommandEvent &);
    void HandleUndo();
    void HandleRedo();

private:
    FilePanel *panel;
};
