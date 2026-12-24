// 2023/07/04 17:46:31 (c) Aleksandr Shevchenko e-mail : Sasha7b9@gmail.com
#include "defines.h"
#include "Utils/StringUtils.h"
#pragma warning(push, 0)
#include <wx/gdicmn.h>
#pragma warning(pop)
#include <cstring>


wxSize BUTTON_SIZE = { BUTTON_WIDTH, BUTTON_HEIGHT };
wxSize BUTTON_SIZE_SMALL = { 100, BUTTON_HEIGHT };


wxString BitSet128::ToASCII() const
{
    return wxString::Format("%08X%08X%08X%08X", word[3], word[2], word[1], word[0]);
}


void BitSet128::FromASCII(const wxString &input)
{
    const wxString value = input.Right(32);

    if (value.length() <= 16)
    {
        word64[1] = 0;

        word64[0] = SU::UInt64FromHex(value);
    }
    else
    {
        word64[1] = SU::UInt64FromHex(value.Left(value.length() - 16));
        word64[0] = SU::UInt64FromHex(value.Right(16));
    }
}


bool BitSet128::operator==(const BitSet128 &rhs) const
{
    return std::memcmp(this, &rhs, sizeof(rhs)) == 0;
}


bool BitSet128::operator!=(const BitSet128 &rhs) const
{
    return std::memcmp(this, &rhs, sizeof(rhs)) != 0;
}
