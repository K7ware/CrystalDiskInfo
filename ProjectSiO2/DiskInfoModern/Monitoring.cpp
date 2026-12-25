#include "stdafx.h"

#include "DiskInfoDefaults.h"
#include "DiskInfoUsb.h"
#include "Settings.h"

#include <format>

namespace SiO2::DiskInfo
{
    std::vector<UsbOption> DiskData::UsbOptions()
    {
        std::vector<UsbOption> Result;
        for (auto const& Entry : UsbSwitches) Result.push_back(Entry.Option);
        return Result;
    }

    std::wstring DiskData::Key(std::size_t Index) const
    {
        if (Index >= Count()) return {};
        auto const& Disk = m_Ata->vars[Index];
        if (!Disk.ModelSerial.IsEmpty()) return Disk.ModelSerial.GetString();
        return std::format(L"PhysicalDrive{}-{}", Disk.PhysicalDriveId, Disk.Model.GetString());
    }

    bool DiskData::IsTarget(std::size_t Index) const
    {
        return Index < Count() && ReadFlag({ Key(Index).c_str(), true, L"AutoRefreshTarget" });
    }

    bool DiskData::SetTarget(std::size_t Index, bool Enable) const
    {
        return Index < Count() && WriteFlag({ Key(Index).c_str(), true, L"AutoRefreshTarget" }, Enable);
    }

    static auto SectorCounts(const CAtaSmart::ATA_SMART_INFO& Disk)
    {
        std::array<int, std::size(SectorCounters)> Counts;
        Counts.fill(-1);
        if (Disk.IsSsd || Disk.IsNVMe || !Disk.IsSmartCorrect) return Counts;
        for (DWORD i = 0; i < Disk.AttributeCount && i < CAtaSmart::MAX_ATTRIBUTE; ++i)
        {
            auto const& Entry = Disk.Attribute[i];
            for (std::size_t j = 0; j < Counts.size(); ++j)
            {
                if (Entry.Id == SectorCounters[j].Id)
                    Counts[j] = MAKEWORD(Entry.RawValue[0], Entry.RawValue[1]);
            }
        }
        return Counts;
    }

    bool DiskData::RestorePower(std::size_t Index)
    {
        auto const& Disk = m_Ata->vars[Index];
        if (Disk.SerialNumber.IsEmpty() || Disk.ModelSerial.IsEmpty()) return true;
        auto State = Power(Index);
        auto Apply = [&](bool Acoustic, bool Supported, bool Enabled, int Current)
        {
            if (!Supported) return true;
            int Value = ReadNumber(Acoustic ? L"Aam" : L"Apm", Disk.ModelSerial, -1, 0, 254);
            if (Value < 0 || (Enabled == (Value != 0) && (!Enabled || Value == Current))) return true;
            return SetPower(Index, Acoustic, Value != 0, Value);
        };
        return Apply(true, State.AamSupported, State.AamEnabled, State.Aam) &&
            Apply(false, State.ApmSupported, State.ApmEnabled, State.Apm);
    }

    std::vector<DiskAlert> DiskData::Read(bool Rescan, bool Automatic)
    {
        std::vector<DiskAlert> Alerts;
        if (!Rescan && m_Ata)
        {
            bool IgnoreC4 = ReadFlag(Flags::IgnoreC4);
            for (DWORD i = 0; i < Count(); ++i)
            {
                if (Automatic && !IsTarget(i)) continue;
                auto& Disk = m_Ata->vars[i];
                auto Previous = Disk.DiskStatus;
                int Temperature = Disk.Temperature;
                int Life = Disk.Life;
                auto Counts = SectorCounts(Disk);
                m_Ata->UpdateSmartInfo(i);
                Disk.DiskStatus = m_Ata->CheckDiskStatus(i);
                Record(i);
                auto Notify = [&](DWORD Id, const std::wstring& Message)
                {
                    Alerts.push_back({ Id, DiskName(i), Message });
                };
                if (Temperature < Disk.AlarmTemperature && Disk.Temperature >= Disk.AlarmTemperature)
                {
                    Notify(606, Text(L"Alarm", L"ALARM_TEMPERATURE") + L": " + Summary(i).Temperature);
                }
                if (Previous != Disk.DiskStatus && Disk.DiskStatus != CAtaSmart::DISK_STATUS_UNKNOWN)
                {
                    Notify(Disk.DiskStatus == CAtaSmart::DISK_STATUS_GOOD || Previous == CAtaSmart::DISK_STATUS_BAD
                        ? 701 : 601, Text(L"Dialog", L"HEALTH_STATUS") + L": " + Summary(i).Health);
                }
                if (Life >= 0 && Disk.Life >= 0 && Life != Disk.Life)
                {
                    Notify(Life > Disk.Life ? 607 : 707, std::format(L"{}: {}% → {}%",
                        SmartText(L"SmartSsd", L"FF"), Life, Disk.Life));
                }
                auto Updated = SectorCounts(Disk);
                for (std::size_t j = 0; j < Updated.size(); ++j)
                {
                    auto const& Counter = SectorCounters[j];
                    if (Counts[j] < 0 || Updated[j] < 0 || Counts[j] == Updated[j] || (Counter.Id == 0xC4 && IgnoreC4)) continue;
                    auto Id = std::format(L"{:02X}", Counter.Id);
                    Notify(Counter.EventId + (Updated[j] > Counts[j] ? 0 : 100), std::format(L"({}) {}: {} → {}",
                        Id, SmartText(L"Smart", Id.c_str()), Counts[j], Updated[j]));
                }
            }
            return Alerts;
        }

        auto Ata = std::make_shared<CAtaSmart>();
        for (auto const& [Option, Flag] : UsbSwitches)
        {
            (*Ata).*Flag = ReadFlag(Option.Setting);
        }
        Ata->CsmiType = ReadNumber(L"Setting", L"CsmiType", CAtaSmart::CSMI_TYPE_ENABLE_AUTO, 0, 3);
        Ata->FlagAMD_RC2 = ReadFlag(Flags::AMD_RC2);
        Ata->FlagMegaRAID = ReadFlag(Flags::MegaRAID);
        Ata->FlagIntelVROC = ReadFlag(Flags::IntelVROC);
        Ata->SetAtaPassThroughSmart(ReadFlag(Flags::AtaPassThroughSmart));
        Ata->Init(TRUE, ReadFlag(Flags::AdvancedDiskSearch), nullptr, ReadFlag(Flags::HD204UI),
            TRUE, ReadFlag(Flags::HideNoSmartDisk), ReadFlag(Flags::SortDriveLetter), ReadFlag(Flags::HideRAIDVolume));

        // Never issue power commands on startup, on selection or when opening
        // a dialog. Only restore explicitly saved settings on a later rescan.
        bool Restore = m_Ata && ReadFlag(Flags::AutoAamApm);
        m_Ata = std::move(Ata);
        for (DWORD i = 0; i < Count(); ++i)
        {
            auto& Disk = m_Ata->vars[i];
            LPCWSTR Name = Disk.ModelSerial;
            Disk.AlarmTemperature = ReadNumber(L"AlarmTemperature", Name, DefaultAlarmTemperature(!!Disk.IsSsd),
                MinimumAlarmTemperature, MaximumAlarmTemperature);
            Disk.AlarmHealthStatus = TRUE;
            auto Threshold = [Name](const CautionThreshold& Item)
            {
                return static_cast<WORD>(ReadNumber(Item.Section, Name, Item.Default, 0, Item.Maximum));
            };
            Disk.Threshold05 = Threshold(CautionThresholds[0]);
            Disk.ThresholdC5 = Threshold(CautionThresholds[1]);
            Disk.ThresholdC6 = Threshold(CautionThresholds[2]);
            Disk.ThresholdFF = Threshold(CautionThresholds[3]);
            Disk.DiskStatus = m_Ata->CheckDiskStatus(i);
            Record(i);
            if (Restore && !RestorePower(i)) Alerts.push_back({ 0, DiskName(i), L"AAM/APM" });
        }
        return Alerts;
    }
}
