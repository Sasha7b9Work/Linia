// 2026/12/11 11:00:01 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/FileOperations/FileOperationsTests.h"
#include "GUI/PageSettings/MyComputer/FilePanelOperations.h"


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
        }
    };

    return group;
}

