#include "defines.h"
#include "GUI/PageSettings/MyComputer/ClipboardManager.h"
#pragma warning(push, 0)
    #include <wx/filename.h>
#pragma warning(pop)


ClipboardManager &ClipboardManager::GetInstance()
{
    static ClipboardManager instance;
    return instance;
}


wxString ClipboardManager::GetOperationDescription() const
{
    if (data.IsEmpty())
    {
        return L("Буфер обмена пуст");
    }

    size_t fileCount = 0, dirCount = 0;

    for (const wxString &filename : data.files)
    {
        if (filename == "..")
        {
            continue;
        }
        wxFileName fullPath(data.sourcePath, filename);
        if (fullPath.IsDir())
        {
            dirCount++;
        }
        else
        {
            fileCount++;
        }
    }

    wxString op = data.isCut ? L("Вырезано") : L("Скопировано");

    if (fileCount > 0 && dirCount > 0)
    {
        return wxString::Format(L("%s: %d файлов и %d папок"), op, (int)fileCount, (int)dirCount);
    }
    else if (fileCount > 0)
    {
        return wxString::Format(L("%s файлов: %d"), op, (int)fileCount);
    }
    else
    {
        return wxString::Format(L("%s папок: %d"), op, (int)dirCount);
    }
}
