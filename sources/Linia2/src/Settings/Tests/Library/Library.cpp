// 2026/05/05 15:11:52 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Settings/Tests/Library/Library.h"


Test *Test::current = nullptr;


LibraryCategory::~LibraryCategory()
{
    for (Test *test : tests)
    {
        delete test;
    }
}


Library::~Library()
{
    for (LibraryCategory *category : categories)
    {
        delete category;
    }
}


bool Library::Read(FileJSON *_file)
{
    bool exist_errors = false;

    using namespace rapidjson;

    file = _file;

    const Document &doc = file->Document();

    if (!doc.IsObject())
    {
        LOG_ERROR("Корень библиотеки не является объектом: %s", _file->GetFullPath().c_str());

        return false;
    }

    for (auto it = doc.MemberBegin(); it != doc.MemberEnd(); ++it)
    {
        if (!it->value.IsObject())
        {
            continue;
        }

        const wxString name = wxString::FromUTF8(it->name.GetString());

        if (name.StartsWith("REM"))             // С последовательности "REM" начинаются комментарии. Пропускаем
        {
            continue;
        }

        LibraryCategory *library = new LibraryCategory();

        if (ParseCategory(library, name, it->value))
        {
            categories.push_back(library);
        }
        else
        {
            delete library;

            exist_errors = true;
        }
    }

    if (exist_errors)
    {
        LOG_ERROR("Errors occurred while parsing the file %s", _file->GetFullPath().c_str());
    }
    else
    {
        LOG_WRITE("Load library from %s is OK!", _file->GetFullPath().c_str());
    }

    return true;
}


bool Library::ParseCategory(LibraryCategory *library, const wxString &name_category, const rapidjson::Value &value)
{
    for (auto it_value = value.MemberBegin(); it_value != value.MemberEnd(); ++it_value)
    {
        if (it_value->value.IsString())
        {
            library->UGO = name_category;

            if (!ParseNameCategory(library, name_category))
            {
                LOG_ERROR("Can not parse category %s", name_category.ToUTF8().data());

                return false;
            }
        }
        else if (it_value->value.IsObject())
        {
            Test *test = new Test{ library };

            test->UGO = wxString::FromUTF8(it_value->name.GetString());

            if (ParseTest(test, it_value->value))
            {
                library->tests.push_back(test);
            }
            else
            {
                delete test;

                return false;
            }
        }
    }

    return true;
}


bool Library::ParseNameCategory(LibraryCategory *library, const wxString &name_category)
{
    library->name = wxString::FromUTF8(file->GetStringValue(name_category, "name"));

    return library->name.Length() != 0;
}


bool Library::ParseTest(Test *test, const rapidjson::Value &value)
{
    for (auto it = value.MemberBegin(); it != value.MemberEnd(); ++it)
    {
        if (it->value.IsString())
        {
            if (wxString(it->name.GetString()) == "name")
            {
                test->name = wxString::FromUTF8(it->value.GetString());
            }
        }
        else if (it->value.IsObject())
        {

        }
    }

    return test->name[0] != '\0';
}


bool Test::IsBJT() const
{
    return lib->UGO == "BJT";
}


bool Test::IsBJTS() const
{
    return lib->UGO == "BJTS";
}


bool Test::IsFET() const
{
    return lib->UGO == "FET";
}


bool Test::IsFETS() const
{
    return lib->UGO == "FETS";
}


bool Test::IsDARL() const
{
    return lib->UGO == "DARL";
}


bool Test::IsTHYR() const
{
    return lib->UGO == "THYR";
}


bool Test::IsDIOD() const
{
    return lib->UGO == "DIOD";
}


bool Test::IsZENER() const
{
    return lib->UGO == "ZENER";
}


bool Test::IsRES() const
{
    return lib->UGO == "RES";
}


bool Test::IsCAP() const
{
    return lib->UGO == "CAP";
}
