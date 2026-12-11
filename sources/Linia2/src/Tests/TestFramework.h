// 2026/12/10 17:05:00 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#pragma once
#include <vector>
#pragma warning(push, 0)
    #include <wx/string.h>
#pragma warning(pop)


namespace Tests
{
    using TestFunction = bool (*)();

    struct TestCase
    {
        wxString name;
        TestFunction function;
        // Краткое описание проверки для подсказки в GUI
        wxString description;
    };

    struct TestGroup
    {
        wxString name;
        std::vector<TestCase> tests;
    };

    struct TestResult
    {
        wxString name;
        bool passed;
    };

    // Все зарегистрированные группы
    const std::vector<const TestGroup *> &AllGroups();

    // Последовательный запуск всех тестов группы
    std::vector<TestResult> RunGroup(const TestGroup &);

    // Запуск программных тестов при старте приложения. false, если хоть один тест не пройден
    bool RunAtStartup();
}

