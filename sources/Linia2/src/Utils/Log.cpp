// 2023/08/31 13:22:41 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Utils/Log.h"
#include "Utils/StringUtils.h"
#include "Windows/ConsoleRS232.h"
#include "Utils/GlobalFunctions.h"
#include "Utils/Timer.h"
#include "IPPP/IDevice.h"
#pragma warning(push, 0)
    #include <wx/textfile.h>
    #include <wx/filename.h>
#pragma warning(pop)
#include <iostream>
#include <mutex>


namespace
{
    // Строки лога формируются в UTF-8; для внешних сообщений допускаем локальную кодировку
    wxString FromLogBytes(pchar text)
    {
        wxString result = wxString::FromUTF8(text);

        if (result.empty() && (text[0] != '\0'))
        {
            result = wxString(text);
        }

        return result;
    }
}


namespace Log
{
    static std::mutex mutex;

    static int counter = 1;

    static wxString file_name;

    static wxTextFile log_file;

    static wxString GetTime();

    // Ограничивает размер файла лога чтобы не тормозил работу приложения
    static void CutSize();

    static void WriteLine(pchar);

    static bool writted = false;
}


void Log::Init()
{
    {
        std::lock_guard<std::mutex> lock(mutex);

        {
            file_name = GF::GetFullPath("Linia.log");

            log_file.Create(file_name);

            if (wxFile::Exists(file_name))
            {
                log_file.Open(file_name);
            }
            else
            {
                log_file.Create(file_name);
            }

            CutSize();

            WriteLine("");
        }
    }

    LOG_WRITE("Start application %s", wxDateTime::Now().Format("%Y-%m-%d %H:%M:%S").ToUTF8().data());
}


wxString Log::FileName()
{
    return file_name;
}


void Log::DeInit()
{
    LOG_WRITE("Exit application %s", wxDateTime::Now().Format("%Y-%m-%d %H:%M:%S").ToUTF8().data());

    std::lock_guard<std::mutex> lock(mutex);

    CutSize();
}


void Log::WriteLine(pchar line)
{
    writted = false;

    log_file.AddLine(FromLogBytes(line));

    std::cerr << line << std::endl;
}


void Log::PeriodicTask()
{
    static TimeMeterMS meter;

    if (meter.ElapsedMS() > 1000)
    {
        meter.Reset();

        if (!writted)
        {
            std::lock_guard<std::mutex> lock(mutex);

            log_file.Write();

            writted = true;
        }
    }
}


void Log::FromDevice(char *line)
{
    std::lock_guard<std::mutex> lock(mutex);

    WriteLine((wxString(REVERSE_PROMT) + FromLogBytes(line)).ToUTF8().data());
}


void Log::ToDevice(char *line)
{
    std::lock_guard<std::mutex> lock(mutex);

    WriteLine((wxString(DIRECT_PROMT) + FromLogBytes(line)).ToUTF8().data());
}


void Log::Error(pchar file, int line, pchar format, ...)
{
    std::lock_guard<std::mutex> lock(mutex);

    char message[1024];

    std::va_list args;
    va_start(args, format);
    std::vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    const wxString text = wxString::Format(wxT("!!! ERROR !!! %3d : %s:%3d : %s : %s"),
        counter++, FromLogBytes(SU::LeaveTheLastOnes(file, 17)), line,
        GetTime(), FromLogBytes(message));

    String text_string("%s", text.ToUTF8().data());

    if (ConsoleRS232::self)
    {
        ConsoleRS232::self->AddLine(FromLogBytes(text_string.c_str()));
    }

    WriteLine(text_string.c_str());
}


void Log::ErrorTrace(pchar file, int line, pchar function, pchar format, ...)
{
    std::lock_guard<std::mutex> lock(mutex);

    char message[1024];

    std::va_list args;
    va_start(args, format);
    std::vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    const wxString text = wxString::Format(wxT("!!! ERROR !!! %3d : %s:%3d : %s() : %s : %s"),
        counter++, FromLogBytes(SU::LeaveTheLastOnes(file, 17)), line,
        FromLogBytes(function), GetTime(), FromLogBytes(message));

    String text_string("%s", text.ToUTF8().data());

    if (ConsoleRS232::self)
    {
        ConsoleRS232::self->AddLine(FromLogBytes(text_string.c_str()));
    }

    WriteLine(text_string.c_str());
}


void Log::Write(pchar file, int line, pchar format, ...)
{
    std::lock_guard<std::mutex> lock(mutex);

    char message[1024];

    std::va_list args;
    va_start(args, format);
    std::vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    const wxString text = wxString::Format(wxT("Log %3d : %s:%3d : %s : %s"),
        counter++, FromLogBytes(SU::LeaveTheLastOnes(file, 27)), line,
        GetTime(), FromLogBytes(message));

    String text_string("%s", text.ToUTF8().data());

    if (ConsoleRS232::self)
    {
        ConsoleRS232::self->AddLine(FromLogBytes(text_string.c_str()));
    }

    WriteLine(text_string.c_str());
}


void Log::LogMCU(pchar message)
{
    std::lock_guard<std::mutex> lock(mutex);

    char buffer[1024];

    std::snprintf(buffer, sizeof(buffer), "%s : %s", GetTime().ToUTF8().data(), message);

    WriteLine(buffer);
}


void Log::WriteTrace(pchar file, int line, pchar function, pchar format, ...)
{
    std::lock_guard<std::mutex> lock(mutex);

    char message[1024];

    std::va_list args;
    va_start(args, format);
    std::vsnprintf(message, sizeof(message), format, args);
    va_end(args);

    const wxString text = wxString::Format(wxT("Log %3d : %s:%3d : %s() : %s : %s"),
        counter++, FromLogBytes(SU::LeaveTheLastOnes(file, 27)), line,
        FromLogBytes(function), GetTime(), FromLogBytes(message));

    String text_string("%s", text.ToUTF8().data());

    if (ConsoleRS232::self)
    {
        ConsoleRS232::self->AddLine(FromLogBytes(text_string.c_str()));
    }

    WriteLine(text_string.c_str());
}


wxString Log::GetTime()
{
    wxDateTime now = wxDateTime::Now();

    return wxString::Format("%02d:%02d:%02d",
        now.GetHour(),
        now.GetMinute(),
        now.GetSecond());
}


void Log::CutSize()
{
    if (log_file.GetLineCount() > 10000)
    {
        while (log_file.GetLineCount() > 9500)
        {
            log_file.RemoveLine(0);
        }
    }
}
