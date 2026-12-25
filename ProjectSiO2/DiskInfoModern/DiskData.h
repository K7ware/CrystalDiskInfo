#pragma once

#include "DiskInfoDefaults.h"
#include "History.h"

#include <Windows.h>

#include <array>
#include <memory>
#include <string>
#include <vector>

class CAtaSmart;

namespace SiO2::DiskInfo
{
    struct DiskSummary
    {
        std::wstring Title;
        std::wstring Drives;
        std::wstring Health;
        std::wstring Life;
        std::wstring Temperature;
        std::wstring HealthColor;
        std::wstring TemperatureColor;
    };

    struct DiskField
    {
        std::wstring Label;
        std::wstring Value;
    };

    struct SmartRow
    {
        std::wstring Color;
        std::array<std::wstring, 6> Cells;
    };

    struct DiskDetails
    {
        std::array<DiskField, 5> Identity;
        std::array<DiskField, 5> Counters;
        std::array<DiskField, 2> Capabilities;
        SmartRow Header;
        std::vector<SmartRow> Attributes;
    };

    struct AlarmSettings
    {
        bool IsSsd = false;
        bool HasLife = false;
        int Temperature = 0;
        std::array<int, std::size(CautionThresholds)> Thresholds = {};
    };

    struct PowerSettings
    {
        bool AamSupported = false;
        bool ApmSupported = false;
        bool AamEnabled = false;
        bool ApmEnabled = false;
        int Aam = 0;
        int Apm = 0;
        int RecommendedAam = 0;
    };

    struct UsbOption
    {
        LPCWSTR Label;
        FlagSetting Setting;
    };

    struct DiskAlert
    {
        DWORD Id;
        std::wstring Title;
        std::wstring Message;
    };

    struct DiskData
    {
        std::wstring Language = L"English";
        bool HideSerialNumber = false;
        bool Fahrenheit = false;
        bool GreenMode = false;
        bool SmartEnglish = false;
        int RawFormat = 0;

        std::vector<std::wstring> Languages();
        std::wstring Text(
            LPCWSTR Section,
            LPCWSTR Key) const;

        std::wstring MenuText(LPCWSTR Key) const;
        std::wstring SmartText(LPCWSTR Section, LPCWSTR Key) const;
        static std::vector<UsbOption> UsbOptions();
        std::vector<DiskAlert> Read(bool Rescan, bool Automatic);
        std::wstring Key(std::size_t Index) const;
        bool IsTarget(std::size_t Index) const;
        bool SetTarget(std::size_t Index, bool Enable) const;
        std::wstring Report() const;
        bool Publish(HKEY Root) const;
        std::size_t Count() const;
        DiskSummary Summary(std::size_t Index) const;
        DiskDetails Details(std::size_t Index) const;
        std::wstring DiskName(std::size_t Index) const;
        static std::vector<std::wstring> Attributes();
        std::vector<GraphMetric> Metrics(int Attribute) const;
        GraphSeries Series(std::size_t Index, const std::wstring& Key, std::size_t MaxPoints) const;
        AlarmSettings Alarms(std::size_t Index) const;
        bool SetAlarms(
            std::size_t Index,
            const AlarmSettings& Settings,
            bool Temperature);
        PowerSettings Power(std::size_t Index) const;
        bool SetPower(
            std::size_t Index,
            bool Acoustic,
            bool Enable,
            int Value);

    private:
        void Record(std::size_t Index);
        bool RestorePower(std::size_t Index);

        std::shared_ptr<CAtaSmart> m_Ata;
        using History = std::map<std::wstring, DiskHistory>;
        std::shared_ptr<History> m_History = std::make_shared<History>();
    };
}
