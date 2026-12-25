#pragma once

#include <Windows.h>

// CrystalDiskInfo 9.9.6 (1c47f11). These values live in the original dialog
// code and resources, not in the storage sources shared by both projects.
namespace SiO2::DiskInfo
{
    struct FlagSetting
    {
        LPCWSTR Key;
        bool Default;
        LPCWSTR Section = L"Setting";
    };

    // DiskInfoDlg.cpp: CDiskInfoDlg constructor and HideSmartInfo.
    // HideSerialNumber and Resident: DiskInfoDlgMenu.cpp and DiskInfoDlgTray.cpp.
    // Share these settings between the menu, scanner and report generator.
    struct Flags
    {
        static constexpr FlagSetting DumpIdentifyDevice = { L"DumpIdentifyDevice", true };
        static constexpr FlagSetting DumpSmartReadData = { L"DumpSmartReadData", true };
        static constexpr FlagSetting DumpSmartReadThreshold = { L"DumpSmartReadThreshold", true };
        static constexpr FlagSetting AsciiView = { L"AsciiView", false };
        static constexpr FlagSetting HideSerialNumber = { L"HideSerialNumber", false };
        static constexpr FlagSetting Resident = { L"Resident", false };
        static constexpr FlagSetting ResidentMinimize = { L"ResidentMinimize", false };
        static constexpr FlagSetting EventLog = { L"EventLog", false };
        static constexpr FlagSetting AlertMail = { L"AlertMail", false };
        static constexpr FlagSetting AutoAamApm = { L"AutoAamApm", false };
        static constexpr FlagSetting AdvancedDiskSearch = { L"AdvancedDiskSearch", false };
        static constexpr FlagSetting AtaPassThroughSmart = { L"AtaPassThroughSmart", true };
        static constexpr FlagSetting Gadget = { L"Gadget", false };
        static constexpr FlagSetting HideSmartInfo = { L"HideSmartInfo", false };
        static constexpr FlagSetting HideNoSmartDisk = { L"HideNoSmartDisk", true };
        static constexpr FlagSetting HideRAIDVolume = { L"HideRAIDVolume", true };
        static constexpr FlagSetting SortDriveLetter = { L"SortDriveLetter", true };
        static constexpr FlagSetting HD204UI = { L"HD204UI", false, L"Workaround" };
        static constexpr FlagSetting IgnoreC4 = { L"IgnoreC4", true, L"Workaround" };
        static constexpr FlagSetting GreenMode = { L"GreenMode", false };
        static constexpr FlagSetting SmartEnglish = { L"SmartEnglish", false };

        // DiskInfoDlgInit.cpp: CDiskInfoDlg::OnInitDialog.
        static constexpr FlagSetting AMD_RC2 = { L"AMD_RC2", true };
        static constexpr FlagSetting MegaRAID = { L"MegaRAID", true };
        static constexpr FlagSetting IntelVROC = { L"IntelVROC", true };

        // GraphDlg.cpp: CGraphDlg::InitVars.
        static constexpr FlagSetting PaintWeekend = { L"PaintWeekend", false };

        // Modern intentionally makes the original AlertSound setting opt-in.
        static constexpr FlagSetting AlertSound = { L"AlertSound", false };
    };

    // DiskInfo.rc: IDR_MAIN_MENU. See DiskInfoDlgInit.cpp for the refresh,
    // startup and zoom choices, DiskInfoDlg.cpp for detection and raw values.
    // Zero disables refresh/detection but is a valid wait time.
    inline constexpr int RefreshMinutes[] = { 1, 3, 5, 10, 30, 60, 120, 180, 360, 720, 1440, 0 };
    inline constexpr int DetectionSeconds[] = { 5, 10, 20, 30, 0 };
    inline constexpr int StartupWaitSeconds[] = { 0, 5, 10, 15, 20, 30, 40, 50, 60, 90, 120, 150, 180, 210, 240 };
    inline constexpr int DefaultStartupWait = 30;
    inline constexpr int ZoomPercentages[] = { 100, 125, 150, 200, 250, 300 };
    inline constexpr LPCWSTR RawValueFormats[] = {
        L"16 [HEX]", L"10 [DEC]", L"10 [DEC] - 2byte", L"10 [DEC] - 1byte"
    };

    // DiskInfoDlgInit.cpp: CDiskInfoDlg::InitAta. Keep the original spelling
    // of the INI sections. Ranges and reset values: HealthDlg.cpp and TemperatureDlg.cpp.
    struct CautionThreshold
    {
        LPCWSTR Id;
        LPCWSTR Section;
        int Default;
        int Maximum;
    };

    inline constexpr CautionThreshold CautionThresholds[] = {
        { L"05", L"ThreasholdOfCaution05", 1, 255 },
        { L"C5", L"ThreasholdOfCautionC5", 1, 255 },
        { L"C6", L"ThreasholdOfCautionC6", 1, 255 },
        { L"FF", L"ThreasholdOfCautionFF", 10, 99 }
    };
    inline constexpr int MinimumAlarmTemperature = 10;
    inline constexpr int MaximumAlarmTemperature = 90;

    constexpr int DefaultAlarmTemperature(bool IsSsd)
    {
        return IsSsd ? 60 : 50;
    }

    // DiskInfoDlg.cpp: CDiskInfoDlg::AlarmHealthStatus (recovery = event + 100).
    // DiskInfoDlgUpdate.cpp: CDiskInfoDlg::SaveSmartInfo uses the same CSV names.
    struct SectorCounter
    {
        BYTE Id;
        LPCWSTR Key;
        DWORD EventId;
    };

    inline constexpr SectorCounter SectorCounters[] = {
        { 0x05, L"ReallocatedSectorsCount", 602 },
        { 0xC4, L"ReallocationEventCount", 603 },
        { 0xC5, L"CurrentPendingSectorCount", 604 },
        { 0xC6, L"UncorrectableSectorCount", 605 }
    };

    // GraphDlg.cpp: CGraphDlg::InitMenuBar and UpdateGraph (CSV names).
    // Modern uses the dashboard labels for temperature and power counters.
    struct GraphCounter
    {
        LPCWSTR Key;
        LPCWSTR Section;
        LPCWSTR Label;
    };

    inline constexpr GraphCounter DriveCounters[] = {
        { L"Temperature", L"Dialog", L"TEMPERATURE" },
        { L"PowerOnHours", L"Dialog", L"POWER_ON_HOURS" },
        { L"PowerOnCount", L"Dialog", L"POWER_ON_COUNT" },
        { L"Life", L"SmartSsd", L"FF" }
    };
    inline constexpr GraphCounter TransferAndWearCounters[] = {
        { L"HostReads", L"Dialog", L"TOTAL_HOST_READS" },
        { L"HostWrites", L"Dialog", L"TOTAL_HOST_WRITES" },
        { L"NandWrites", L"Dialog", L"TOTAL_NAND_WRITES" },
        { L"GBytesErased", L"SmartSandForce", L"64" },
        { L"WearLevelingCount", L"Dialog", L"WEAR_LEVELING_COUNT" }
    };

    // DiskInfo.rc: IDR_GRAPH_MENU. GraphDlg.cpp: CGraphDlg::OnPoint* and
    // SetTimeFormat callers. Use wcsftime's %Y for Flot's four-digit %y.
    inline constexpr int GraphPointLimits[] = {
        100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 2000, 3000, 4000, 5000
    };

    struct GraphTimeFormat
    {
        LPCWSTR Label;
        LPCWSTR Pattern;
    };

    inline constexpr GraphTimeFormat GraphTimeFormats[] = {
        { L"MM/DD hh:mm", L"%m/%d %H:%M" },
        { L"MM/DD", L"%m/%d" },
        { L"YYYY/MM/DD hh:mm", L"%Y/%m/%d %H:%M" },
        { L"YYYY/MM/DD", L"%Y/%m/%d" },
        { L"DD/MM/YYYY hh:mm", L"%d/%m/%Y %H:%M" },
        { L"DD/MM/YYYY", L"%d/%m/%Y" },
        { L"DD.MM.YYYY hh:mm", L"%d.%m.%Y %H:%M" },
        { L"DD.MM.YYYY", L"%d.%m.%Y" }
    };

    // GraphDlg.cpp: CGraphDlg::InitVars, m_DefaultLineColor. Keep COLORREF
    // (0x00BBGGRR) here. Unassigned disk slots are black; MAX_DISK is the threshold.
    inline constexpr COLORREF GraphLineColors[] = {
        0xff9797, 0x40c2ed, 0x4b4bcb, 0xc6ac8c, 0x4da74d, 0xaa1c4a, 0x1191bb, 0x47189e,
        0xc17453, 0x1a7612, 0xff6c35, 0x24676f, 0x0b29a4, 0xd2958c, 0x575700, 0x808080,
        0x787878, 0x707070, 0x686868, 0x606060, 0x585858, 0x505050, 0x484848, 0x404040,
        0x383838, 0x303030, 0x282828, 0x202020, 0x181818, 0x101010, 0x080808, 0x000000
    };
    inline constexpr COLORREF GraphThresholdColor = 0x4a24ff;
}
