// 2026/12/11 11:00:01 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/FileOperations/FileOperationsTests.h"
#include "GUI/PageSettings/MyComputer/FilePanelOperations.h"
#include "GUI/PageSettings/MyComputer/FileOperations.h"
#include "GUI/PageSettings/MyComputer/FilePanelController.h"
#include "Utils/GlobalFunctions.h"
#include "Settings/FileJSON.h"
#include "IPPP/Real/RealDevice.h"
#pragma warning(push, 0)
    #include <wx/file.h>
    #include <wx/filename.h>
#pragma warning(pop)


namespace
{
    bool FileOpTest_SameFTPSourceAndDestination()
    {
        const FilePanelOperations::FTPTransferPaths paths =
            FilePanelOperations::MakeFTPTransferPaths(wxT("192.168.1.10"), wxT("/home/pi/data"),
                                                      wxT("192.168.1.10"), wxT("/home/pi/data/"),
                                                      wxT("file.bin"));

        if (!paths.sameLocation)
        {
            LOG_ERROR("Совпадающие FTP-каталоги не распознаны");

            return false;
        }

        if ((paths.source != wxT("/home/pi/data/file.bin")) ||
            (paths.destination != wxT("/home/pi/data/file.bin")))
        {
            LOG_ERROR("Неверные пути: источник %s, приёмник %s",
                paths.source.ToUTF8().data(), paths.destination.ToUTF8().data());

            return false;
        }

        return true;
    }


    bool FileOpTest_DifferentFTPDirectories()
    {
        const FilePanelOperations::FTPTransferPaths paths =
            FilePanelOperations::MakeFTPTransferPaths(wxT("192.168.1.10"), wxT("/home/pi/data"),
                                                      wxT("192.168.1.10"), wxT("/home/pi/other"),
                                                      wxT("file.bin"));

        if (paths.sameLocation)
        {
            LOG_ERROR("Разные FTP-каталоги ошибочно признаны совпадающими");

            return false;
        }

        if ((paths.source != wxT("/home/pi/data/file.bin")) ||
            (paths.destination != wxT("/home/pi/other/file.bin")))
        {
            LOG_ERROR("Неверные пути: источник %s, приёмник %s",
                paths.source.ToUTF8().data(), paths.destination.ToUTF8().data());

            return false;
        }

        return true;
    }


    bool FileOpTest_DifferentFTPHosts()
    {
        const FilePanelOperations::FTPTransferPaths paths =
            FilePanelOperations::MakeFTPTransferPaths(wxT("192.168.1.10"), wxT("/home/pi/data"),
                                                      wxT("192.168.1.11"), wxT("/home/pi/data"),
                                                      wxT("file.bin"));

        if (paths.sameLocation)
        {
            LOG_ERROR("Разные FTP-хосты ошибочно признаны совпадающими");

            return false;
        }

        return true;
    }


    bool FileOpTest_FTPRootDirectory()
    {
        const FilePanelOperations::FTPTransferPaths paths =
            FilePanelOperations::MakeFTPTransferPaths(wxT("192.168.1.10"), wxT("/"),
                                                      wxT("192.168.1.10"), wxT("/"),
                                                      wxT("file.bin"));

        if ((paths.source != wxT("/file.bin")) ||
            (paths.destination != wxT("/file.bin")))
        {
            LOG_ERROR("Неверные пути для корневого каталога: источник %s, приёмник %s",
                paths.source.ToUTF8().data(), paths.destination.ToUTF8().data());

            return false;
        }

        return paths.sameLocation;
    }


    bool FileOpTest_UndoMove()
    {
        const wxString sep = wxFileName::GetPathSeparator();
        const wxString base = wxFileName::GetTempDir() + sep + wxT("linia_undo_move_test");

        if (wxDirExists(base))
        {
            FileOperations::DeleteDirectory(base, nullptr);
        }

        const wxString srcDir = base + sep + wxT("src");
        const wxString destDir = base + sep + wxT("dest");

        wxMkdir(base);
        wxMkdir(srcDir);
        wxMkdir(destDir);

        const wxString srcFile = srcDir + sep + wxT("file.txt");
        {
            wxFile file;

            if (!file.Create(srcFile) || (file.Write(wxT("data"), 4) != 4))
            {
                file.Close();
                FileOperations::DeleteDirectory(base, nullptr);

                return false;
            }
        }

        const wxString srcSubDir = srcDir + sep + wxT("sub");
        wxMkdir(srcSubDir);

        const wxString srcSubFile = srcSubDir + sep + wxT("nested.txt");
        {
            wxFile file;

            if (!file.Create(srcSubFile) || (file.Write(wxT("x"), 1) != 1))
            {
                file.Close();
                FileOperations::DeleteDirectory(base, nullptr);

                return false;
            }
        }

        FileOperations::MoveFile(srcFile, destDir + sep + wxT("file.txt"), true);
        FileOperations::MoveDirectory(srcSubDir, destDir + sep + wxT("sub"), nullptr);

        wxArrayString files;
        files.Add(wxT("file.txt"));
        files.Add(wxT("sub"));

        FileOperation op(OperationType::MOVE, files, srcDir, destDir);

        const FileOperationResult result = FilePanelOperations::UndoMove(op, nullptr);

        const bool passed = result.success &&
                            wxFileExists(srcFile) &&
                            !wxFileExists(destDir + sep + wxT("file.txt")) &&
                            wxDirExists(srcSubDir) &&
                            wxFileExists(srcSubFile) &&
                            !wxDirExists(destDir + sep + wxT("sub"));

        if (!passed)
        {
            LOG_ERROR("Отмена перемещения не вернула файлы и папки в исходный каталог");
        }

        FileOperations::DeleteDirectory(base, nullptr);

        return passed;
    }


    bool FileOpTest_FTPPathParsing()
    {
        const wxString url = wxT("ftp://192.168.1.10/home/pi/data");

        if (FilePanelController::ExtractFTPPath(url) != wxT("/home/pi/data"))
        {
            LOG_ERROR("Из FTP URL извлечён неверный путь: %s",
                FilePanelController::ExtractFTPPath(url).ToUTF8().data());

            return false;
        }

        if (FilePanelController::ExtractFTPPath(wxT("ftp://192.168.1.10")) != wxT("/"))
        {
            LOG_ERROR("FTP URL без пути должен давать корневой каталог");

            return false;
        }

        if (FilePanelController::ReplaceFTPPath(url, wxT("/home/pi/other")) != wxT("ftp://192.168.1.10/home/pi/other"))
        {
            LOG_ERROR("При замене FTP-пути искажён префикс URL: %s",
                FilePanelController::ReplaceFTPPath(url, wxT("/home/pi/other")).ToUTF8().data());

            return false;
        }

        return true;
    }


    bool FileOpTest_JSONRootNotObject()
    {
        const wxString name = wxT("linia_json_root_test.json");
        const wxString path = wxString::FromUTF8(GF::GetFullPath(name.ToUTF8().data()).c_str());

        auto RemoveFile = [&path]()
        {
            if (wxFileExists(path))
            {
                wxRemoveFile(path);
            }
        };

        RemoveFile();

        {
            wxFile file;

            const char content[] = "[1, 2, 3]";

            if (!file.Create(path) || (file.Write(content, sizeof(content) - 1) != (ssize_t)(sizeof(content) - 1)))
            {
                file.Close();
                RemoveFile();

                return false;
            }
        }

        FileJSON json;
        const bool loaded = json.Load(name.ToUTF8().data());

        RemoveFile();

        if (loaded)
        {
            LOG_ERROR("FileJSON принял JSON с массивом в корне");

            return false;
        }

        return true;
    }


    bool FileOpTest_DataDirectory()
    {
        const wxString dir = RealDevice::DataDirectory();

#ifdef _WIN32
        if (!dir.StartsWith(wxT("D:\\")))
        {
            LOG_ERROR("Каталог файлов данных на Windows: %s, ожидался D:\\",
                dir.ToUTF8().data());

            return false;
        }
#else
        if (dir != wxT("/mnt/nvme/data/"))
        {
            LOG_ERROR("Каталог файлов данных на Linux: %s", dir.ToUTF8().data());

            return false;
        }
#endif

        return true;
    }
}


const Tests::TestGroup &FileOperationsTests::Group()
{
    static const Tests::TestGroup group
    {
        wxT("Тесты файловых операций"),
        {
            { wxT("FTP: один каталог"),       FileOpTest_SameFTPSourceAndDestination,
                wxT("Совпадающие FTP-каталоги распознаются, пути собираются верно") },
            { wxT("FTP: разные каталоги"),    FileOpTest_DifferentFTPDirectories,
                wxT("Разные каталоги одного хоста не считаются совпадающими") },
            { wxT("FTP: разные хосты"),       FileOpTest_DifferentFTPHosts,
                wxT("Одинаковые каталоги на разных хостах не считаются совпадающими") },
            { wxT("FTP: корневой каталог"),   FileOpTest_FTPRootDirectory,
                wxT("Корневой FTP-каталог даёт путь /file.bin без двойного слеша") },
            { wxT("Отмена MOVE"),             FileOpTest_UndoMove,
                wxT("Отмена перемещения возвращает файлы и папки в исходный каталог") },
            { wxT("FTP: разбор URL"),         FileOpTest_FTPPathParsing,
                wxT("Извлечение пути из FTP URL и замена пути сохраняют хост") },
            { wxT("JSON: корень не объект"),   FileOpTest_JSONRootNotObject,
                wxT("FileJSON отклоняет JSON-файл, корень которого не является объектом") },
            { wxT("Каталог данных"),           FileOpTest_DataDirectory,
                wxT("Каталог файлов данных зависит от платформы") },
        }
    };

    return group;
}

