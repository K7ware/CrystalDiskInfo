#pragma once

#include "DiskData.h"

namespace SiO2::DiskInfo
{
    constexpr UINT TrayMessage = WM_APP + 1;
    constexpr UINT_PTR RefreshTimer = 1;
    constexpr UINT_PTR DetectionTimer = 2;

    enum class TrayCommand : UINT
    {
        Show = 1,
        Refresh,
        Rescan,
        Exit
    };

    bool SetResident(HWND WindowHandle, bool Enable);
    TrayCommand ShowTrayMenu(HWND WindowHandle, const DiskData& Data, bool Busy);
    bool StartupEnabled();
    bool SetStartup(bool Enable);
    bool OpenManagementConsole(HWND WindowHandle, bool Disks);
    bool OpenWebsite(HWND WindowHandle, const std::wstring& Address);
    bool HasMailHelper();
    bool ConfigureMail(HWND WindowHandle);
    bool Notify(const DiskAlert& Alert, bool EventLog, bool Mail, HWND WindowHandle);
    bool SaveReport(HWND WindowHandle, const DiskData& Data, bool Image);

    struct Gadget
    {
        bool Update(const DiskData& Data);
        void Close();

    private:
        HKEY m_Key = nullptr;
    };
}
