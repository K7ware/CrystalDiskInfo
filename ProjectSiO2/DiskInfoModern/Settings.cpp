#include "stdafx.h"
#include "Settings.h"

#include <set>

namespace SiO2::DiskInfo
{
    const std::filesystem::path& ApplicationDirectory()
    {
        static const auto Directory = []()
        {
            WCHAR Path[32768] = {};
            ::GetModuleFileNameW(nullptr, Path, ARRAYSIZE(Path));
            return std::filesystem::path(Path).parent_path();
        }();
        return Directory;
    }

    static LPCWSTR SettingsPath()
    {
        static const auto Path = ApplicationDirectory() / L"DiskInfoModern.ini";
        return Path.c_str();
    }

    std::wstring ReadSetting(LPCWSTR Key)
    {
        std::wstring Value(32768, L'\0');
        ::GetPrivateProfileStringFx(L"Setting", Key, L"", Value.data(),
            static_cast<DWORD>(Value.size()), SettingsPath());
        Value.resize(wcslen(Value.c_str()));
        return Value;
    }

    int ReadNumber(
        LPCWSTR Section,
        LPCWSTR Key,
        int Default,
        int Minimum,
        int Maximum)
    {
        int Value = ::GetPrivateProfileIntFx(Section, Key, Default, SettingsPath());
        return Value >= Minimum && Value <= Maximum ? Value : Default;
    }

    bool ReadFlag(const FlagSetting& Setting)
    {
        return ReadNumber(Setting.Section, Setting.Key, Setting.Default, 0, 1) != 0;
    }

    bool WriteFlag(const FlagSetting& Setting, bool Value)
    {
        return WriteSetting(Setting.Section, Setting.Key, Value ? L"1" : L"0");
    }

    bool WriteSetting(
        LPCWSTR Section,
        LPCWSTR Key,
        const std::wstring& Value)
    {
        // The profile APIs otherwise create ANSI files, losing non-ASCII paths.
        HANDLE File = ::CreateFileW(SettingsPath(), GENERIC_WRITE,
            FILE_SHARE_READ, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (File != INVALID_HANDLE_VALUE)
        {
            constexpr WCHAR Bom = 0xFEFF;
            DWORD Written = 0;
            BOOL Success = ::WriteFile(File, &Bom, sizeof(Bom), &Written, nullptr);
            ::CloseHandle(File);
            if (!Success || Written != sizeof(Bom)) return false;
        }
        else if (::GetLastError() != ERROR_FILE_EXISTS)
        {
            return false;
        }
        return !!::WritePrivateProfileStringFx(Section, Key, Value.c_str(), SettingsPath());
    }

    FontSettings FontSettings::Load()
    {
        FontSettings Result;
        Result.Face = ReadSetting(L"FontFace");
        int Scale = ReadNumber(L"Setting", L"FontScale", 100, 50, 150);
        if (Scale % 10 == 0) Result.Scale = Scale;
        return Result;
    }

    bool FontSettings::Save() const
    {
        return WriteSetting(L"Setting", L"FontFace", Face) &&
            WriteSetting(L"Setting", L"FontScale", std::to_wstring(Scale));
    }

    static int CALLBACK CollectFont(
        const LOGFONTW* Font,
        const TEXTMETRICW*,
        DWORD,
        LPARAM Context)
    {
        if (Font->lfFaceName[0] != L'@' && Font->lfCharSet != SYMBOL_CHARSET)
        {
            reinterpret_cast<std::set<std::wstring>*>(Context)->insert(Font->lfFaceName);
        }
        return TRUE;
    }

    std::vector<std::wstring> EnumerateFonts()
    {
        std::set<std::wstring> Names;
        HDC Context = ::GetDC(nullptr);
        if (Context)
        {
            LOGFONTW Font = {};
            Font.lfCharSet = DEFAULT_CHARSET;
            ::EnumFontFamiliesExW(Context, &Font, CollectFont,
                reinterpret_cast<LPARAM>(&Names), 0);
            ::ReleaseDC(nullptr, Context);
        }
        return { Names.begin(), Names.end() };
    }
}
