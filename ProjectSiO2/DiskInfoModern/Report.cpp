#include "stdafx.h"
#include <AtaSmart.h>
#include <OsInfoFx.h>

#include "DiskData.h"
#include "Settings.h"

#include <algorithm>
#include <format>

namespace SiO2::DiskInfo
{
    static void Dump(
        std::wstring& Report,
        LPCWSTR Name,
        const void* Source,
        bool Ascii,
        bool Identify = false,
        int SerialOffset = -1)
    {
        BYTE Data[512];
        std::memcpy(Data, Source, sizeof(Data));
        // Mask the copy, not the live IDENTIFY buffer, before either rendering.
        if (SerialOffset >= 0) std::memset(Data + SerialOffset, 0xFF, 20);
        Report += std::format(L"\r\n-- {} --\r\n     ", Name);
        int Columns = Identify ? 10 : 16;
        for (int i = 0; i < Columns; ++i)
        {
            Report += Identify ? std::format(L"    {}", i) : std::format(L" +{:X}", i);
        }
        Report += L"\r\n";
        int Step = Identify ? 2 : 1;
        for (int Offset = 0; Offset < 512; Offset += Columns * Step)
        {
            Report += Identify ? std::format(L"{:03}: ", Offset / 2) : std::format(L"{:03X}: ", Offset);
            int End = (std::min)(Offset + Columns * Step, 512);
            for (int i = Offset; i < End; i += Step)
            {
                Report += Identify ? std::format(L"{:04X} ", MAKEWORD(Data[i], Data[i + 1]))
                                   : std::format(L"{:02X} ", Data[i]);
            }
            if (Ascii)
            {
                Report.append(1 + (Columns - (End - Offset) / Step) * (Step * 2 + 1), L' ');
                for (int i = Offset; i < End; ++i)
                {
                    BYTE Byte = Data[Identify ? (i ^ 1) : i];
                    Report += Byte >= 32 && Byte <= 126 ? static_cast<WCHAR>(Byte) : L'.';
                }
            }
            Report += L"\r\n";
        }
    }

    std::wstring DiskData::Report() const
    {
        if (!Count()) return {};
        bool Identify = ReadFlag(Flags::DumpIdentifyDevice);
        bool Smart = ReadFlag(Flags::DumpSmartReadData);
        bool Threshold = ReadFlag(Flags::DumpSmartReadThreshold);
        bool Ascii = ReadFlag(Flags::AsciiView);
        SYSTEMTIME Now = {};
        ::GetLocalTime(&Now);
        CString Os, Name, Version, Architecture;
        ::GetOsName(Os, Name, Version, Architecture);
        auto Result = std::format(L"CrystalDiskInfo {}.{}.{} (C) 2008-2026 hiyohiyo\r\n"
            L"Crystal Dew World: https://crystalmark.info/\r\n\r\nOS : {}\r\n"
            L"Date : {:04}/{:02}/{:02} {:02}:{:02}:{:02}\r\n\r\n",
            MILE_PROJECT_VERSION_MAJOR, MILE_PROJECT_VERSION_MINOR, MILE_PROJECT_VERSION_BUILD,
            Os.GetString(), Now.wYear, Now.wMonth, Now.wDay, Now.wHour, Now.wMinute, Now.wSecond);
        // The controller map can contain PnP instance IDs with embedded serials.
        if (!HideSerialNumber) Result += std::format(L"-- Controller Map --\r\n{}\r\n", m_Ata->m_ControllerMap.GetString());
        Result += L"-- Disk List --\r\n";
        for (std::size_t i = 0; i < Count(); ++i)
        {
            auto const& Disk = m_Ata->vars[i];
            Result += std::format(L"({:02}) {} [{}] {} {}\r\n", i + 1, Summary(i).Title,
                Disk.PhysicalDriveId, Disk.CommandTypeString.GetString(), Disk.DriveMap.GetString());
        }
        for (std::size_t i = 0; i < Count(); ++i)
        {
            auto const& Disk = m_Ata->vars[i];
            auto Info = Summary(i);
            auto Fields = Details(i);
            Result += std::format(L"\r\n-- {} --\r\n", DiskName(i));
            auto Append = [&](auto const& Group)
            {
                for (auto const& Field : Group)
                {
                    if (Field.Label != L"----") Result += Field.Label + L" : " + Field.Value + L"\r\n";
                }
            };
            Append(Fields.Identity);
            Append(Fields.Counters);
            Append(Fields.Capabilities);
            Result += Text(L"Dialog", L"TEMPERATURE") + L" : " + Info.Temperature + L"\r\n";
            Result += Text(L"Dialog", L"HEALTH_STATUS") + L" : " + Info.Health + L" " + Info.Life + L"\r\n";
            Result += L"\r\n-- S.M.A.R.T. --\r\n";
            auto AddRow = [&](SmartRow const& Row)
            {
                for (std::size_t j = 0; j < Row.Cells.size(); ++j)
                {
                    if (Fields.Header.Cells[j].empty()) continue;
                    if (j) Result += L'\t';
                    Result += Row.Cells[j];
                }
                Result += L"\r\n";
            };
            AddRow(Fields.Header);
            for (auto const& Row : Fields.Attributes) AddRow(Row);
            bool Nvme = Disk.IsNVMe || Disk.DiskVendorId == CAtaSmart::SSD_VENDOR_NVME;
            if (Identify) Dump(Result, L"IDENTIFY_DEVICE", &Disk.IdentifyDevice, Ascii, true,
                HideSerialNumber ? (Nvme ? 4 : 20) : -1);
            if (Smart) Dump(Result, Nvme ? L"SMART_NVME" : L"SMART_READ_DATA", Disk.SmartReadData, Ascii);
            if (Threshold && !Nvme) Dump(Result, L"SMART_READ_THRESHOLD", Disk.SmartReadThreshold, Ascii);
        }
        return Result;
    }

    bool DiskData::Publish(HKEY Root) const
    {
        auto Number = [](HKEY Key, LPCWSTR Name, DWORD Value)
        {
            return ::RegSetValueExW(Key, Name, 0, REG_DWORD,
                reinterpret_cast<const BYTE*>(&Value), sizeof(Value)) == ERROR_SUCCESS;
        };
        auto String = [](HKEY Key, LPCWSTR Name, const std::wstring& Value)
        {
            return ::RegSetValueExW(Key, Name, 0, REG_SZ, reinterpret_cast<const BYTE*>(Value.c_str()),
                static_cast<DWORD>((Value.size() + 1) * sizeof(WCHAR))) == ERROR_SUCCESS;
        };
        if (!Number(Root, L"Version", 1)) return false;
        for (std::size_t i = 0; i < Count(); ++i)
        {
            auto const& Disk = m_Ata->vars[i];
            auto Info = Summary(i);
            auto Name = std::format(L"Disk{}", i);
            auto Id = HideSerialNumber ? Name : Key(i);
            if (Id.empty() || Id.find_first_of(L"\\/") != std::wstring::npos) return false;
            HKEY Subkey = nullptr;
            if (::RegCreateKeyExW(Root, Id.c_str(), 0, nullptr, REG_OPTION_VOLATILE,
                KEY_SET_VALUE, nullptr, &Subkey, nullptr) != ERROR_SUCCESS) return false;
            auto Size = Disk.TotalDiskSize >= 1000 ? std::format(L"{:.1f} GB", Disk.TotalDiskSize / 1000.0)
                                                 : std::format(L"{} MB", Disk.TotalDiskSize);
            bool Success = String(Root, Name.c_str(), Id) && String(Subkey, L"DriveLetter", Info.Drives) &&
                String(Subkey, L"Model", Disk.Model.GetString()) && String(Subkey, L"DiskSize", Size) &&
                String(Subkey, L"Temperature", Info.Temperature) && Number(Subkey, L"DiskStatus", Disk.DiskStatus) &&
                String(Subkey, L"TemperatureClass", Info.TemperatureColor == L"Bad" ? L"temperatureBad" :
                    Info.TemperatureColor == L"Unknown" ? L"temperatureUnknown" : L"temperatureGood");
            ::RegCloseKey(Subkey);
            if (!Success) return false;
        }
        return Number(Root, L"DiskCount", static_cast<DWORD>(Count())) &&
            Number(Root, L"LastUpdate", static_cast<DWORD>(::GetTickCount64()));
    }
}
