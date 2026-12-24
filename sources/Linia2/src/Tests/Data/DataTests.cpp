// 2025/09/07 19:42:29 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Tests/Data/DataTests.h"
#include "Settings/Tests/Ranges.h"
#include "Data/Data.h"
#include "Utils/GlobalFunctions.h"


namespace
{
    bool DataTest_ConverterI()
    {
        bool correct = true;

        for (TypeValue t = (TypeValue::E)0; t.value < TypeValue::Count; ++t)
        {
            for (RangeI r = (RangeI::E)0; r.value < RangeI::Count; ++r)
            {
                DataConverterI converter{ t.value, r.value };

                RowRange::E row = RowRange::_124;

                double abs = r.MaxValueAbs(row);

                int adc = converter.InverseConvert(abs);

                double abs_2 = converter.Convert(adc);

                if (!GF::ApproxEqual(abs, abs_2))
                {
                    LOG_ERROR("Конвертер I: тип %d, диапазон %s: %.10e != %.10e, отношение %.10e",
                        (int)t.value, r.Name(row).ToUTF8().data(), abs, abs_2, abs / abs_2);

                    correct = false;
                }
            }
        }

        return correct;
    }


    bool DataTest_ConverterU()
    {
        bool correct = true;

        for (TypeValue t = (TypeValue::E)0; t.value < TypeValue::Count; ++t)
        {
            for (RangeU r = (RangeU::E)0; r.value < RangeU::Count; ++r)
            {
                DataConverterU converter{ t.value, r.value };

                RowRange::E row = RowRange::_124;

                double abs = r.MaxValueAbs(row);

                int adc = converter.InverseConvert(abs);

                double abs_2 = converter.Convert(adc);

                if (!GF::ApproxEqual(abs, abs_2))
                {
                    LOG_ERROR("Конвертер U: тип %d, диапазон %s: %.10e != %.10e, отношение %.10e",
                        (int)t.value, r.Name(row).ToUTF8().data(), abs, abs_2, abs / abs_2);

                    correct = false;
                }
            }
        }

        return correct;
    }


    bool DataTest_RangeMaxValues()
    {
        const RangeI range_500nA(RangeI::_400_500nA);

        if (!GF::ApproxEqual(range_500nA.MaxValueAbs(RowRange::_125), 5e-7))
        {
            LOG_ERROR("Диапазон 500 nA: max_abs = %.10e, ожидалось 5e-7",
                range_500nA.MaxValueAbs(RowRange::_125));

            return false;
        }

        const RangeI range_10A(RangeI::_10A);

        if (!GF::ApproxEqual(range_10A.MaxValueAbs(RowRange::_125), 1e1))
        {
            LOG_ERROR("Диапазон 10 A: max_abs = %.10e, ожидалось 10",
                range_10A.MaxValueAbs(RowRange::_125));

            return false;
        }

        return true;
    }
}


const Tests::TestGroup &DataTests::Group()
{
    static const Tests::TestGroup group
    {
        wxT("Тесты данных"),
        {
            { wxT("DataConverterI"), DataTest_ConverterI,
                wxT("Обратное и прямое преобразование тока для всех типов и диапазонов (строка 124)") },
            { wxT("DataConverterU"), DataTest_ConverterU,
                wxT("Обратное и прямое преобразование напряжения для всех типов и диапазонов (строка 124)") },
            { wxT("Максимумы диапазонов"), DataTest_RangeMaxValues,
                wxT("Максимальные значения диапазонов тока 500 nA и 10 A в строке 125") },
        }
    };

    return group;
}

