// 2026/12/10 17:05:01 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/TestFramework.h"
#include "Tests/Communication/CommunicationTests.h"
#include "Tests/Data/DataTests.h"
#include "Tests/FileOperations/FileOperationsTests.h"
#include "Tests/GUI/GUITests.h"
#include "Tests/SCPI/SCPITests.h"
#include "Tests/Units/UnitsTests.h"


const std::vector<const Tests::TestGroup *> &Tests::AllGroups()
{
    static const std::vector<const TestGroup *> groups
    {
        &UnitsTests::Group(),
        &DataTests::Group(),
        &SCPITests::Group(),
        &CommunicationTests::Group(),
        &GUITests::Group(),
        &FileOperationsTests::Group(),
    };

    return groups;
}


std::vector<Tests::TestResult> Tests::RunGroup(const TestGroup &group)
{
    std::vector<TestResult> results;

    results.reserve(group.tests.size());

    for (const TestCase &test : group.tests)
    {
        bool passed = test.function ? test.function() : false;

        results.push_back({ test.name, passed });
    }

    return results;
}


bool Tests::RunAtStartup()
{
    bool passed = true;

    const TestGroup *groups[] =
    {
        &DataTests::Group(),
        &SCPITests::Group(),
        &CommunicationTests::Group(),
        &GUITests::Group(),
        &FileOperationsTests::Group(),
    };

    for (const TestGroup *group : groups)
    {
        for (const TestResult &result : RunGroup(*group))
        {
            if (!result.passed)
            {
                passed = false;

                LOG_ERROR("Тест не пройден: %s (группа: %s)",
                    result.name.ToUTF8().data(), group->name.ToUTF8().data());
            }
        }
    }

    if (passed)
    {
        LOG_WRITE("Все программные тесты пройдены");
    }

    return passed;
}

