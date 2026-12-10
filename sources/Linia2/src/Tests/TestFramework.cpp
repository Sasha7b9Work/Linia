// 2026/12/10 17:05:01 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/TestFramework.h"
#include "Tests/Units/UnitsTests.h"


const std::vector<const Tests::TestGroup *> &Tests::AllGroups()
{
    static const std::vector<const TestGroup *> groups
    {
        &UnitsTests::Group(),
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

