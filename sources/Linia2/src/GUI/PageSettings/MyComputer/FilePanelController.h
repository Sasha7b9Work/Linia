#pragma once
#pragma warning(push, 0)
    #include <wx/arrstr.h>
    #include <wx/filename.h>
#pragma warning(pop)


class FilePanel;


class FilePanelController
{
public:
    explicit FilePanelController(FilePanel *_view);

    // Извлекает путь из FTP URL: "ftp://host/dir" -> "/dir", без пути -> "/"
    static wxString ExtractFTPPath(const wxString &url);

    // Подставляет новый путь в FTP URL, сохраняя "ftp://host"
    static wxString ReplaceFTPPath(const wxString &url, const wxString &newPath);

    void RefreshFileList();
    void SetPath(const wxString &path);
    wxString GetCurrentPath() const
    {
        return currentPath;
    }
    wxArrayString GetSelectedFiles() const;
    bool HasSelectedFiles() const;

    void OnPathChanged(const wxString &newPath);
    void OnItemActivated(long itemIndex);
    void OnItemSelected(long itemIndex);
    void UpdateStatusForSelection() const;

private:
    void PopulateFileList();
    void PopulateLocalFileList();
    void PopulateFTPFileList();
    void AddDirectoryItem(const wxString &name, const wxString &displayName = "");
    void AddFileItem(const wxFileName &);
    void AddFTPItem(const wxString &name, bool isDir, wxULongLong size = 0);

    FilePanel *view;
    wxString currentPath;

    bool updatingPath = false;
};
