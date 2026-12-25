#pragma once

// The shared disk sources include stdafx.h. Keep the MFC dialog headers and
// their application globals out of the XAML project.
#include <Windows.h>
#include <atlstr.h>
#include <atlcoll.h>
#include <comutil.h>
#include <CompileOptions.h>

#ifdef JMICRON_USB_RAID_SUPPORT
#include "DiskInfoSigners.h"
#endif

template<typename T, typename Arg = const T&>
class CArray : public ATL::CAtlArray<T>
{
public:
    INT_PTR GetCount() const noexcept
    {
        return static_cast<INT_PTR>(ATL::CAtlArray<T>::GetCount());
    }
};

using CStringArray = CArray<CString>;

#include <UtilityFx.h>

inline void AfxExtractSubString(
    CString& Value,
    const CString& Text,
    int Index,
    wchar_t Separator)
{
    CStringArray Parts;
    ::SplitCString(Text, CString(Separator), Parts);
    Value = Index >= 0 && Index < Parts.GetCount() ? Parts[Index] : CString();
}

inline void AfxMessageBox(
    LPCWSTR Message)
{
    ::OutputDebugStringW(Message);
}
