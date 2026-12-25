#include "stdafx.h"
#include <AtaSmart.h>

#include "DiskData.h"
#include "DiskInfoDefaults.h"
#include "Settings.h"

#include <algorithm>
#include <format>

namespace SiO2::DiskInfo
{
    using Drive = CAtaSmart::ATA_SMART_INFO;

    static const std::filesystem::path& LanguageDirectory()
    {
        static const auto Directory = ApplicationDirectory() / L"CdiResource" / L"language";
        return Directory;
    }

    static std::wstring ReadText(
        const std::wstring& Language,
        LPCWSTR Section,
        LPCWSTR Key)
    {
        WCHAR Buffer[512] = {};
        auto Path = LanguageDirectory() / (Language + L".lang");
        ::GetPrivateProfileStringFx(
            Section, Key, L"", Buffer, ARRAYSIZE(Buffer), Path.c_str());
        return Buffer;
    }

    static std::wstring Features(const Drive& Disk)
    {
        std::wstring Result;
        auto Add = [&](BOOL Supported, LPCWSTR Name)
        {
            if (Supported)
            {
                if (!Result.empty())
                {
                    Result += L", ";
                }
                Result += Name;
            }
        };
        Add(Disk.IsSmartSupported, L"S.M.A.R.T.");
        Add(Disk.IsApmSupported, L"APM");
        Add(Disk.IsAamSupported, L"AAM");
        Add(Disk.IsNcqSupported, L"NCQ");
        Add(Disk.IsTrimSupported, L"TRIM");
        Add(Disk.IsDeviceSleepSupported, L"DevSleep");
        Add(Disk.IsStreamingSupported, L"Streaming");
        Add(Disk.IsGplSupported, L"GPL");
        Add(Disk.IsVolatileWriteCachePresent, L"VolatileWriteCache");
        return Result;
    }

    static std::wstring RawValue(const Drive& Disk, DWORD Index, int Format)
    {
        // All four views share the vendor's byte order, least significant first.
        const auto& Entry = Disk.Attribute[Index];
        bool JMicron = Disk.DiskVendorId == CAtaSmart::SSD_VENDOR_JMICRON && Disk.IsRawValues8;
        bool Indilinx = Disk.DiskVendorId == CAtaSmart::SSD_VENDOR_INDILINX;
        BYTE Bytes[8] = {};
        int Count = 0;
        if (Indilinx) Bytes[Count++] = Entry.CurrentValue;
        if (JMicron || Indilinx) Bytes[Count++] = Entry.WorstValue;
        for (BYTE Byte : Entry.RawValue) Bytes[Count++] = Byte;
        if (JMicron || Disk.DiskVendorId == CAtaSmart::SSD_VENDOR_SANDFORCE ||
            Disk.DiskVendorId == CAtaSmart::SSD_VENDOR_NVME) Bytes[Count++] = Entry.Reserved;

        std::uint64_t Value = 0;
        for (int i = Count; i; --i) Value = (Value << 8) | Bytes[i - 1];
        if (!Format) return std::format(L"{:0{}X}", Value, Count * 2);
        if (Format == 1) return std::to_wstring(Value);
        int Bits = Format == 2 ? 16 : 8;
        std::wstring Result;
        for (int Shift = (Count * 8 - 1) / Bits * Bits; Shift >= 0; Shift -= Bits)
        {
            if (!Result.empty()) Result += L' ';
            Result += std::to_wstring((Value >> Shift) & ((1u << Bits) - 1));
        }
        return Result;
    }

    static LPCWSTR AttributeColor(const Drive& Disk, DWORD Index, LPCWSTR Good)
    {
        const auto& Entry = Disk.Attribute[Index];
        if (Disk.IsNVMe)
        {
            if (Disk.Model.Find(L"Parallels") == 0 ||
                Disk.Model.Find(L"VMware") == 0 || Disk.Model.Find(L"QEMU") == 0)
            {
                return L"Unknown";
            }
            if ((Entry.Id == 1 && Entry.RawValue[0]) ||
                (Entry.Id == 2 && Disk.Temperature >= Disk.AlarmTemperature))
            {
                return L"Bad";
            }
            if (Entry.Id == 3 && Disk.AttributeCount >= 4)
            {
                BYTE Spare = Entry.RawValue[0];
                BYTE Limit = Disk.Attribute[3].RawValue[0];
                if (Limit <= 100 && (Spare || Limit))
                {
                    if (Spare < Limit) return L"Bad";
                    if (Spare == Limit && Limit != 100) return L"Caution";
                }
            }
            if (Entry.Id == 5 && 100 - Entry.RawValue[0] <= Disk.ThresholdFF)
            {
                return L"Caution";
            }
            return Good;
        }
        if (!Disk.IsSmartCorrect || !Disk.IsThresholdCorrect || Disk.IsThresholdBug)
        {
            return L"Unknown";
        }
        if (Entry.CurrentValue < Disk.Threshold[Index].ThresholdValue)
        {
            return L"Bad";
        }
        if (!Disk.IsSsd)
        {
            WORD Limit = 0;
            switch (Entry.Id)
            {
            case 0x05: Limit = Disk.Threshold05; break;
            case 0xC5: Limit = Disk.ThresholdC5; break;
            case 0xC6: Limit = Disk.ThresholdC6; break;
            }
            if (Limit && MAKEWORD(Entry.RawValue[0], Entry.RawValue[1]) >= Limit)
            {
                return L"Caution";
            }
        }
        return Good;
    }

    std::vector<std::wstring> DiskData::Languages()
    {
        std::vector<std::wstring> Result;
        auto Locale = std::format(L"0x{:04X}", ::GetUserDefaultUILanguage());
        std::error_code Error;
        for (const auto& Entry : std::filesystem::directory_iterator(
            LanguageDirectory(), Error))
        {
            if (Entry.path().extension() != L".lang") continue;
            auto Name = Entry.path().stem().wstring();
            auto Locales = ReadText(Name, L"Language", L"LOCALE_ID");
            if (Locales.find(Locale) != std::wstring::npos)
            {
                Language = Name;
            }
            Result.push_back(Name);
        }
        std::sort(Result.begin(), Result.end());
        auto Saved = ReadSetting(L"Language");
        if (std::binary_search(Result.begin(), Result.end(), Saved)) Language = Saved;
        return Result;
    }

    std::wstring DiskData::Text(LPCWSTR Section, LPCWSTR Key) const
    {
        auto Value = ReadText(Language, Section, Key);
        if (Value.empty() && Language != L"English")
        {
            Value = ReadText(L"English", Section, Key);
        }
        return Value;
    }

    std::wstring DiskData::MenuText(LPCWSTR Key) const
    {
        auto Label = Text(L"Menu", Key);
        auto Position = Label.find(L"(&");
        if (Position != std::wstring::npos && Position + 4 <= Label.size() && Label[Position + 3] == L')')
        {
            Label.erase(Position, 4);
        }
        std::erase(Label, L'&');
        return Label;
    }

    std::wstring DiskData::SmartText(LPCWSTR Section, LPCWSTR Key) const
    {
        return SmartEnglish ? ReadText(L"English", Section, Key) : Text(Section, Key);
    }

    std::size_t DiskData::Count() const
    {
        return m_Ata ? m_Ata->vars.GetCount() : 0;
    }

    std::wstring DiskData::DiskName(std::size_t Index) const
    {
        const auto& Disk = m_Ata->vars[Index];
        auto Name = std::format(L"({:02}) {}", Index + 1, Disk.Model.GetString());
        if (Disk.IsSsd) Name += L"  [SSD]";
        if (!Disk.DriveMap.IsEmpty())
        {
            Name += std::format(L"  ({})", Disk.DriveMap.GetString());
        }
        else if (Disk.PhysicalDriveId >= 0)
        {
            Name += std::format(L"  ({} {})", Text(L"DiskStatus", L"DISK"), Disk.PhysicalDriveId);
        }
        return Name;
    }

    void DiskData::Record(std::size_t Index)
    {
        const auto& Disk = m_Ata->vars[Index];
        auto& Log = (*m_History)[Disk.ModelSerial.GetString()];
        auto Time = std::time(nullptr);
        if (Disk.Temperature > -300) Log.Record(L"Temperature", Disk.Temperature, Time);
        int Hours = Disk.MeasuredPowerOnHours > 0 ? Disk.MeasuredPowerOnHours : Disk.DetectedPowerOnHours;
        if (Hours >= 0) Log.Record(L"PowerOnHours", Hours, Time);
        Log.Record(L"PowerOnCount", static_cast<int>(Disk.PowerOnCount), Time);
        if (Disk.Life >= 0) Log.Record(L"Life", Disk.Life, Time);
        if (Disk.HostWrites >= 0) Log.Record(L"HostWrites", Disk.HostWrites, Time);
        if (Disk.HostReads >= 0) Log.Record(L"HostReads", Disk.HostReads, Time);
        if (Disk.NandWrites >= 0) Log.Record(L"NandWrites", Disk.NandWrites, Time);
        if (Disk.GBytesErased >= 0) Log.Record(L"GBytesErased", Disk.GBytesErased, Time);
        if (Disk.WearLevelingCount >= 0) Log.Record(L"WearLevelingCount", Disk.WearLevelingCount, Time);
        if (Disk.IsNVMe || Disk.DiskVendorId == CAtaSmart::SSD_VENDOR_INDILINX) return;
        for (DWORD i = 0; i < Disk.AttributeCount && i < CAtaSmart::MAX_ATTRIBUTE; ++i)
        {
            const auto& Entry = Disk.Attribute[i];
            if (Entry.Id == 0 || Entry.Id == 0xFF) continue;
            int Limit = Disk.IsThresholdCorrect ? Disk.Threshold[i].ThresholdValue : -1;
            Log.Record(std::format(L"{:02X}", Entry.Id), Entry.CurrentValue, Time, Limit);
            int Raw = MAKEWORD(Entry.RawValue[0], Entry.RawValue[1]);
            for (auto const& Counter : SectorCounters)
            {
                if (Counter.Id == Entry.Id) Log.Record(Counter.Key, Raw, Time);
            }
        }
    }

    std::vector<std::wstring> DiskData::Attributes()
    {
        std::vector<std::wstring> Names;
        for (auto Name : attributeString) Names.emplace_back(Name);
        return Names;
    }

    std::vector<GraphMetric> DiskData::Metrics(int Attribute) const
    {
        std::vector<GraphMetric> Result;
        auto Add = [&](const std::wstring& Key, LPCWSTR Section, LPCWSTR Id)
        {
            for (std::size_t i = 0; i < Count(); ++i)
            {
                const auto& Disk = m_Ata->vars[i];
                auto Entry = m_History->find(Disk.ModelSerial.GetString());
                if (Entry == m_History->end() || !Entry->second.Contains(Key)) continue;
                auto Vendor = Attribute >= 0 && Attribute < static_cast<int>(std::size(attributeString))
                    ? attributeString[Attribute] : Disk.SmartKeyName.GetString();
                auto Name = SmartText(Section ? Section : Vendor, Id);
                if (Name.empty()) Name = SmartText(L"Smart", L"VENDOR_SPECIFIC");
                if (!Section) Name = L"[" + Key + L"]  " + Name + L"  ·  " + SmartText(L"Dialog", L"LIST_CURRENT");
                else if (wcscmp(Section, L"Smart") == 0) Name = std::format(L"[{}]  {}", Id, Name);
                Result.push_back({ Key, Name });
                break;
            }
        };
        for (auto const& Counter : DriveCounters) Add(Counter.Key, Counter.Section, Counter.Label);
        for (auto const& Counter : SectorCounters)
        {
            auto Id = std::format(L"{:02X}", Counter.Id);
            Add(Counter.Key, L"Smart", Id.c_str());
        }
        for (auto const& Counter : TransferAndWearCounters) Add(Counter.Key, Counter.Section, Counter.Label);
        for (int i = 1; i < 255; ++i)
        {
            auto Id = std::format(L"{:02X}", i);
            Add(Id, nullptr, Id.c_str());
        }
        return Result;
    }

    GraphSeries DiskData::Series(std::size_t Index, const std::wstring& Key, std::size_t MaxPoints) const
    {
        const auto& Disk = m_Ata->vars[Index];
        auto Entry = m_History->find(Disk.ModelSerial.GetString());
        if (Entry == m_History->end()) return {};
        auto Result = Entry->second.Read(Entry->first, Key, MaxPoints);
        if (Key == L"Temperature")
        {
            Result.Threshold = Disk.AlarmTemperature;
            if (Fahrenheit)
            {
                Result.Threshold = Result.Threshold * 9 / 5 + 32;
                for (auto& Sample : Result.Samples) Sample.Value = Sample.Value * 9 / 5 + 32;
            }
        }
        else if (Key == L"Life") Result.Threshold = Disk.ThresholdFF;
        else if (!Disk.IsSsd)
        {
            if (Key == L"ReallocatedSectorsCount") Result.Threshold = Disk.Threshold05;
            if (Key == L"CurrentPendingSectorCount") Result.Threshold = Disk.ThresholdC5;
            if (Key == L"UncorrectableSectorCount") Result.Threshold = Disk.ThresholdC6;
        }
        return Result;
    }

    AlarmSettings DiskData::Alarms(std::size_t Index) const
    {
        const auto& Disk = m_Ata->vars[Index];
        AlarmSettings Result;
        Result.IsSsd = !!Disk.IsSsd;
        Result.HasLife = Disk.Life >= 0;
        Result.Temperature = Disk.AlarmTemperature;
        Result.Thresholds = { Disk.Threshold05, Disk.ThresholdC5, Disk.ThresholdC6, Disk.ThresholdFF };
        return Result;
    }

    bool DiskData::SetAlarms(
        std::size_t Index,
        const AlarmSettings& Settings,
        bool Temperature)
    {
        if (Index >= Count()) return false;
        auto& Disk = m_Ata->vars[Index];
        auto Save = [&](LPCWSTR Section, int Value)
        {
            return !Disk.ModelSerial.IsEmpty() &&
                WriteSetting(Section, Disk.ModelSerial, std::to_wstring(Value));
        };
        if (Temperature)
        {
            if (!Save(L"AlarmTemperature", Settings.Temperature)) return false;
            Disk.AlarmTemperature = Settings.Temperature;
        }
        else if (Disk.IsSsd)
        {
            if (Disk.Life < 0 || !Save(CautionThresholds[3].Section, Settings.Thresholds[3])) return false;
            Disk.ThresholdFF = static_cast<WORD>(Settings.Thresholds[3]);
        }
        else
        {
            for (std::size_t i = 0; i < 3; ++i)
            {
                if (!Save(CautionThresholds[i].Section, Settings.Thresholds[i])) return false;
            }
            Disk.Threshold05 = static_cast<WORD>(Settings.Thresholds[0]);
            Disk.ThresholdC5 = static_cast<WORD>(Settings.Thresholds[1]);
            Disk.ThresholdC6 = static_cast<WORD>(Settings.Thresholds[2]);
        }
        Disk.DiskStatus = m_Ata->CheckDiskStatus(static_cast<DWORD>(Index));
        return true;
    }

    PowerSettings DiskData::Power(std::size_t Index) const
    {
        const auto& Disk = m_Ata->vars[Index];
        if (Disk.CommandType == CAtaSmart::CMD_TYPE_SCSI_MINIPORT ||
            Disk.CommandType == CAtaSmart::CMD_TYPE_SILICON_IMAGE ||
            Disk.CommandType == CAtaSmart::CMD_TYPE_CSMI) return {};
        DWORD i = static_cast<DWORD>(Index);
        return { !!Disk.IsAamSupported, !!Disk.IsApmSupported,
            !!Disk.IsAamEnabled, !!Disk.IsApmEnabled, m_Ata->GetAamValue(i),
            m_Ata->GetApmValue(i), m_Ata->GetRecommendAamValue(i) };
    }

    bool DiskData::SetPower(
        std::size_t Index,
        bool Acoustic,
        bool Enable,
        int Value)
    {
        if (Index >= Count()) return false;
        auto Current = Power(Index);
        if (!(Acoustic ? Current.AamSupported : Current.ApmSupported)) return false;
        if (Enable && (Value < (Acoustic ? 0x80 : 1) || Value > 0xFE)) return false;
        DWORD i = static_cast<DWORD>(Index);
        BYTE Level = static_cast<BYTE>(Value);
        BOOL Success = Acoustic
            ? (Enable ? m_Ata->EnableAam(i, Level) : m_Ata->DisableAam(i))
            : (Enable ? m_Ata->EnableApm(i, Level) : m_Ata->DisableApm(i));
        if (!Success || !m_Ata->UpdateIdInfo(i)) return false;
        auto Updated = Power(Index);
        if ((Acoustic ? Updated.AamEnabled : Updated.ApmEnabled) != Enable ||
            (Enable && (Acoustic ? Updated.Aam : Updated.Apm) != Value)) return false;
        const auto& Disk = m_Ata->vars[Index];
        if (!Disk.SerialNumber.IsEmpty() && !Disk.ModelSerial.IsEmpty())
        {
            // Keep enable state and level atomic. Zero means explicitly disabled.
            WriteSetting(Acoustic ? L"Aam" : L"Apm", Disk.ModelSerial,
                std::to_wstring(Enable ? Value : 0));
        }
        return true;
    }

    DiskSummary DiskData::Summary(std::size_t Index) const
    {
        DiskSummary Result;
        Result.HealthColor = Result.TemperatureColor = L"Unknown";
        if (Index >= Count())
        {
            Result.Title = Text(L"Message", L"DISK_NOT_FOUND");
            return Result;
        }
        const auto& Disk = m_Ata->vars[Index];
        auto Capacity = Disk.TotalDiskSize >= 1000
            ? std::format(L"{:.1f} GB", Disk.TotalDiskSize / 1000.0)
            : Disk.TotalDiskSize ? std::format(L"{} MB", Disk.TotalDiskSize)
                                 : Text(L"Dialog", L"UNKNOWN");
        Result.Title = std::format(L"{} : {}", Disk.Model.GetString(), Capacity);
        Result.Drives = Disk.DriveMap;
        auto Good = GreenMode ? L"GoodGreen" : L"Good";
        switch (Disk.DiskStatus)
        {
        case CAtaSmart::DISK_STATUS_GOOD:
            Result.Health = Text(L"DiskStatus", L"GOOD");
            Result.HealthColor = Good;
            break;
        case CAtaSmart::DISK_STATUS_CAUTION:
            Result.Health = Text(L"DiskStatus", L"CAUTION");
            Result.HealthColor = L"Caution";
            break;
        case CAtaSmart::DISK_STATUS_BAD:
            Result.Health = Text(L"DiskStatus", L"BAD");
            Result.HealthColor = L"Bad";
            break;
        default:
            Result.Health = Text(L"DiskStatus", L"UNKNOWN");
            break;
        }
        if (Disk.Life >= 0)
        {
            Result.Life = std::format(L"{} %", Disk.Life);
        }
        Result.Temperature = L"--";
        if (Disk.Temperature > -300)
        {
            Result.Temperature = std::to_wstring(
                Fahrenheit ? Disk.Temperature * 9 / 5 + 32 : Disk.Temperature);
            Result.TemperatureColor = Disk.Temperature >= Disk.AlarmTemperature
                ? L"Bad" : Good;
        }
        Result.Temperature += Fahrenheit ? L" °F" : L" °C";
        return Result;
    }

    DiskDetails DiskData::Details(std::size_t Index) const
    {
        DiskDetails Result;
        auto Label = [&](LPCWSTR Key) { return Text(L"Dialog", Key); };
        auto& Identity = Result.Identity;
        auto& Counters = Result.Counters;
        Identity[0].Label = Label(L"FIRMWARE");
        Identity[1].Label = Label(L"SERIAL_NUMBER");
        Identity[2].Label = Label(L"INTERFACE");
        Identity[3].Label = Label(L"TRANSFER_MODE");
        Identity[4].Label = Label(L"DRIVE_LETTER");
        Counters[0].Label = Label(L"BUFFER_SIZE");
        Counters[1].Label = Label(L"NV_CACHE_SIZE");
        Counters[2].Label = Label(L"ROTATION_RATE");
        Counters[3].Label = Label(L"POWER_ON_COUNT");
        Counters[4].Label = Label(L"POWER_ON_HOURS");
        Result.Capabilities[0].Label = Label(L"STANDARD");
        Result.Capabilities[1].Label = Label(L"FEATURE");
        if (Index >= Count()) return Result;

        const auto& Disk = m_Ata->vars[Index];
        Identity[0].Value = Disk.FirmwareRev;
        Identity[1].Value = HideSerialNumber
            ? std::wstring(Disk.SerialNumber.GetLength(), L'*')
            : std::wstring(Disk.SerialNumber.GetString());
        Identity[2].Value = Disk.Interface;
        if (!Disk.CurrentTransferMode.IsEmpty() || !Disk.MaxTransferMode.IsEmpty())
        {
            Identity[3].Value = Disk.CurrentTransferMode + L" | " + Disk.MaxTransferMode;
        }
        Identity[4].Value = Disk.DriveMap;
        Result.Capabilities[0].Value = Disk.MajorVersion;
        if (!Disk.MinorVersion.IsEmpty())
        {
            Result.Capabilities[0].Value += L" | " + Disk.MinorVersion;
        }
        Result.Capabilities[1].Value = Features(Disk);

        if (Disk.HostReads >= 0)
        {
            Counters[0] = { Label(L"TOTAL_HOST_READS"), std::format(L"{} GB", Disk.HostReads) };
        }
        else if (Disk.BufferSize)
        {
            Counters[0].Value = Disk.BufferSize == 0xFFFF * 512
                ? L">= 32 MB" : std::format(L"{} KB", Disk.BufferSize / 1024);
        }
        else Counters[0] = { L"----", L"----" };
        if (Disk.HostWrites >= 0)
        {
            Counters[1] = { Label(L"TOTAL_HOST_WRITES"), std::format(L"{} GB", Disk.HostWrites) };
        }
        else if (Disk.NvCacheSize)
        {
            Counters[1].Value = std::format(L"{} MB", Disk.NvCacheSize / 1024 / 1024);
        }
        else Counters[1] = { L"----", L"----" };
        if (Disk.NandWrites >= 0)
        {
            Counters[2] = { Label(L"TOTAL_NAND_WRITES"), std::format(L"{} GB", Disk.NandWrites) };
        }
        else if (Disk.GBytesErased >= 0)
        {
            Counters[2] = { Text(L"SmartSandForce", L"64"), std::format(L"{} GB", Disk.GBytesErased) };
        }
        else if (Disk.NominalMediaRotationRate)
        {
            Counters[2].Value = Disk.NominalMediaRotationRate == 1
                ? L"---- (SSD)" : std::format(L"{} RPM", Disk.NominalMediaRotationRate);
        }
        else Counters[2] = { L"----", L"----" };
        Counters[3].Value = Disk.PowerOnCount
            ? std::format(L"{} {}", Disk.PowerOnCount, Label(L"POWER_ON_COUNT_UNIT"))
            : Label(L"UNKNOWN");
        int Hours = Disk.MeasuredPowerOnHours > 0
            ? Disk.MeasuredPowerOnHours : Disk.DetectedPowerOnHours;
        Counters[4].Value = Hours >= 0
            ? std::format(L"{} {}", Hours, Label(L"POWER_ON_HOURS_UNIT"))
            : Label(L"UNKNOWN");

        bool Normalized = Disk.DiskVendorId != CAtaSmart::SSD_VENDOR_NVME &&
            Disk.DiskVendorId != CAtaSmart::SSD_VENDOR_INDILINX;
        bool Threshold = Normalized && !(Disk.IsRawValues8 &&
            Disk.DiskVendorId == CAtaSmart::SSD_VENDOR_JMICRON);
        auto Header = [&](LPCWSTR Key) { return SmartText(L"Dialog", Key); };
        Result.Header.Cells = { Header(L"LIST_ID"), Header(L"LIST_ATTRIBUTE_NAME"),
            Normalized ? Header(L"LIST_CURRENT") : L"",
            Threshold ? Header(L"LIST_WORST") : L"",
            Threshold ? Header(L"LIST_THRESHOLD") : L"", Header(L"LIST_RAW_VALUES") };
        auto VendorSpecific = SmartText(L"Smart", L"VENDOR_SPECIFIC");
        for (DWORD i = 0; i < Disk.AttributeCount && i < CAtaSmart::MAX_ATTRIBUTE; ++i)
        {
            const auto& Entry = Disk.Attribute[i];
            if (Entry.Id == 0 || Entry.Id == 0xFF) continue;
            SmartRow Row;
            Row.Color = AttributeColor(Disk, i, GreenMode ? L"GoodGreen" : L"Good");
            Row.Cells[0] = std::format(L"{:02X}", Entry.Id);
            Row.Cells[1] = SmartText(Disk.SmartKeyName, Row.Cells[0].c_str());
            if (Row.Cells[1].empty()) Row.Cells[1] = VendorSpecific;
            if (Normalized) Row.Cells[2] = std::to_wstring(Entry.CurrentValue);
            if (Threshold)
            {
                Row.Cells[3] = std::to_wstring(Entry.WorstValue);
                Row.Cells[4] = Disk.IsThresholdCorrect
                    ? std::to_wstring(Disk.Threshold[i].ThresholdValue) : L"---";
            }
            Row.Cells[5] = RawValue(Disk, i, RawFormat);
            Result.Attributes.push_back(std::move(Row));
        }
        return Result;
    }
}
