#pragma once

#include "DiskInfoDefaults.h"

#include <Windows.h>
#include <filesystem>
#include <string>
#include <vector>

namespace SiO2::DiskInfo
{
    const std::filesystem::path& ApplicationDirectory();

    std::wstring ReadSetting(
        LPCWSTR Key);

    int ReadNumber(
        LPCWSTR Section,
        LPCWSTR Key,
        int Default,
        int Minimum,
        int Maximum);

    bool ReadFlag(const FlagSetting& Setting);
    bool WriteFlag(const FlagSetting& Setting, bool Value);

    bool WriteSetting(
        LPCWSTR Section,
        LPCWSTR Key,
        const std::wstring& Value);

    struct FontSettings
    {
        std::wstring Face;
        int Scale = 100;

        static FontSettings Load();
        bool Save() const;
    };

    std::vector<std::wstring> EnumerateFonts();
}
