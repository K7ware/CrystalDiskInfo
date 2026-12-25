#include "pch.h"
#include "MainPage.h"
#include "DiskInfoDefaults.h"
#include "Utils.h"

#include <algorithm>
#include <dbt.h>
#include <winrt/Windows.UI.Xaml.Automation.h>

namespace winrt
{
    using Windows::UI::Xaml::Automation::AutomationProperties;
    using Windows::UI::Xaml::Controls::MenuFlyoutItem;
    using Windows::UI::Xaml::Controls::MenuFlyoutSeparator;
    using Windows::UI::Xaml::Controls::ToggleMenuFlyoutItem;
    using Windows::UI::Xaml::Visibility;
}

namespace winrt::DiskInfoModern::implementation
{
    using SiO2::DiskInfo::Flags;

    void MainPage::InitializeMenus()
    {
        auto Weak = this->get_weak();
        auto Bind = [Weak](winrt::ToggleMenuFlyoutItem const& Item, SiO2::DiskInfo::FlagSetting Setting)
        {
            Item.IsChecked(SiO2::DiskInfo::ReadFlag(Setting));
            Item.Click([Weak, Setting](winrt::IInspectable const& sender, winrt::RoutedEventArgs const&)
            {
                auto Page = Weak.get();
                auto Item = sender.as<winrt::ToggleMenuFlyoutItem>();
                bool Value = Item.IsChecked();
                if (!Page || Page->m_Reading || Page->m_DialogOpen ||
                    !SiO2::DiskInfo::WriteFlag(Setting, Value))
                {
                    Item.IsChecked(!Value);
                    if (Page) Page->ShowError(Item.Text().c_str());
                    return;
                }
                Page->SetOption(Setting.Key, Value);
            });
        };
        Bind(this->IdentifyItem(), Flags::DumpIdentifyDevice);
        Bind(this->SmartDataItem(), Flags::DumpSmartReadData);
        Bind(this->SmartThresholdItem(), Flags::DumpSmartReadThreshold);
        Bind(this->AsciiItem(), Flags::AsciiView);
        Bind(this->HideSerialItem(), Flags::HideSerialNumber);
        Bind(this->ResidentItem(), Flags::Resident);
        Bind(this->AlertItem(), Flags::AlertSound);
        Bind(this->EventItem(), Flags::EventLog);
        Bind(this->MailItem(), Flags::AlertMail);
        Bind(this->AutoPowerItem(), Flags::AutoAamApm);
        Bind(this->SearchItem(), Flags::AdvancedDiskSearch);
        Bind(this->PassThroughItem(), Flags::AtaPassThroughSmart);
        Bind(this->AmdItem(), Flags::AMD_RC2);
        Bind(this->MegaRaidItem(), Flags::MegaRAID);
        Bind(this->VrocItem(), Flags::IntelVROC);
        Bind(this->GadgetItem(), Flags::Gadget);
        Bind(this->HideSmartItem(), Flags::HideSmartInfo);
        Bind(this->HideNoSmartItem(), Flags::HideNoSmartDisk);
        Bind(this->HideRaidItem(), Flags::HideRAIDVolume);
        Bind(this->SamsungItem(), Flags::HD204UI);
        Bind(this->IgnoreC4Item(), Flags::IgnoreC4);
        Bind(this->GreenItem(), Flags::GreenMode);
        Bind(this->SmartEnglishItem(), Flags::SmartEnglish);
        this->m_Data.HideSerialNumber = this->HideSerialItem().IsChecked();
        this->m_Data.GreenMode = this->GreenItem().IsChecked();
        this->m_Data.SmartEnglish = this->SmartEnglishItem().IsChecked();
        this->m_HideSmart = this->HideSmartItem().IsChecked();
        this->SmartCard().Visibility(this->m_HideSmart ? winrt::Visibility::Collapsed : winrt::Visibility::Visible);
        this->StartupItem().IsChecked(SiO2::DiskInfo::StartupEnabled());
        if (this->ResidentItem().IsChecked()) this->SetOption(Flags::Resident.Key, true);
        bool Mail = SiO2::DiskInfo::HasMailHelper();
        this->MailItem().IsEnabled(Mail);
        this->MailSettingsItem().IsEnabled(Mail);
        if (!Mail) this->MailItem().IsChecked(false);

        auto Usb = this->UsbMenu().Items();
        for (auto const& Option : SiO2::DiskInfo::DiskData::UsbOptions())
        {
            winrt::ToggleMenuFlyoutItem Item;
            Item.Text(Option.Label);
            Bind(Item, Option.Setting);
            Usb.Append(Item);
        }
        Usb.Append(winrt::MenuFlyoutSeparator());
        for (bool Enable : { true, false })
        {
            winrt::MenuFlyoutItem All;
            winrt::AutomationProperties::SetAutomationId(All, Enable ? L"UsbEnableAll" : L"UsbDisableAll");
            All.Click([Weak, Enable](winrt::IInspectable const&, winrt::RoutedEventArgs const&)
            {
                auto Page = Weak.get();
                if (!Page || Page->m_Reading || Page->m_DialogOpen) return;
                UINT i = 0;
                for (auto const& Option : SiO2::DiskInfo::DiskData::UsbOptions())
                {
                    if (SiO2::DiskInfo::WriteFlag(Option.Setting, Enable))
                        Page->UsbMenu().Items().GetAt(i).as<winrt::ToggleMenuFlyoutItem>().IsChecked(Enable);
                    else Page->ShowError(Option.Label);
                    ++i;
                }
            });
            Usb.Append(All);
        }
        for (auto const& Name : this->m_Data.Languages())
        {
            winrt::ToggleMenuFlyoutItem Item;
            Item.Text(Name);
            Item.Click([Weak, Name](winrt::IInspectable const&, winrt::RoutedEventArgs const&)
            {
                if (auto Page = Weak.get(); Page && !Page->m_Reading && !Page->m_DialogOpen)
                {
                    Page->m_Data.Language = Name;
                    SiO2::DiskInfo::WriteSetting(L"Setting", L"Language", Name);
                    Page->UpdateLanguage();
                    Page->UpdateDrives();
                }
            });
            auto Group = Name.front() < L'O' ? this->LanguageFirst() : this->LanguageLast();
            Group.Items().Append(Item);
        }

        DEV_BROADCAST_DEVICEINTERFACE_W Filter = {};
        Filter.dbcc_size = sizeof(Filter);
        Filter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
        // GUID_DEVINTERFACE_DISK also covers disks with no mounted volume.
        Filter.dbcc_classguid = { 0x53f56307, 0xb6bf, 0x11d0, { 0x94, 0xf2, 0x00, 0xa0, 0xc9, 0x1e, 0xfb, 0x8b } };
        this->m_Notification = ::RegisterDeviceNotificationW(this->m_WindowHandle, &Filter, DEVICE_NOTIFY_WINDOW_HANDLE);
    }

    void MainPage::SetOption(LPCWSTR Key, bool Value)
    {
        std::wstring_view Name(Key);
        if (Name == Flags::Resident.Key)
        {
            if (SiO2::DiskInfo::SetResident(this->m_WindowHandle, Value)) this->m_Resident = Value;
            else
            {
                this->ResidentItem().IsChecked(this->m_Resident);
                SiO2::DiskInfo::WriteFlag(Flags::Resident, this->m_Resident);
                this->ShowError(this->m_Data.MenuText(L"RESIDENT"));
            }
            return;
        }
        if (Name == Flags::HideSerialNumber.Key) this->m_Data.HideSerialNumber = Value;
        else if (Name == Flags::GreenMode.Key) this->m_Data.GreenMode = Value;
        else if (Name == Flags::SmartEnglish.Key)
        {
            this->m_Data.SmartEnglish = Value;
            this->IgnoreC4Item().Text(L"[Ignore] (C4) " + this->m_Data.SmartText(L"Smart", L"C4"));
        }
        else if (Name == Flags::HideSmartInfo.Key)
        {
            this->m_HideSmart = Value;
            this->SmartCard().Visibility(Value ? winrt::Visibility::Collapsed : winrt::Visibility::Visible);
            this->ResizeDashboard();
            return;
        }
        else if (Name == Flags::Gadget.Key)
        {
            if (!Value) this->m_Gadget.Close();
        }
        else if (Name == Flags::AdvancedDiskSearch.Key || Name == Flags::HideNoSmartDisk.Key ||
            Name == Flags::HideRAIDVolume.Key || Name == Flags::HD204UI.Key || Name == Flags::AtaPassThroughSmart.Key)
        {
            this->ReadDisks(true);
            return;
        }
        else return; // Bridge and RAID options take effect on the next rescan.
        this->UpdateDrives();
    }

    void MainPage::UpdateChoices()
    {
        using SiO2::DiskInfo::ConfigureChoices;
        using SiO2::DiskInfo::MenuChoice;
        auto Weak = this->get_weak();
        auto Menu = [this](LPCWSTR Key) { return this->m_Data.MenuText(Key); };
        auto Usb = this->UsbMenu().Items();
        Usb.GetAt(Usb.Size() - 2).as<winrt::MenuFlyoutItem>().Text(this->m_Data.Text(L"TrayMenu", L"ENABLE_ALL"));
        Usb.GetAt(Usb.Size() - 1).as<winrt::MenuFlyoutItem>().Text(this->m_Data.Text(L"TrayMenu", L"DISABLE_ALL"));
        auto Times = [&](std::span<const int> Values, LPCWSTR Unit, bool Disable)
        {
            std::vector<MenuChoice> Result;
            auto Suffix = L" " + Menu(Unit);
            for (int i : Values) Result.push_back({ i, i || !Disable ? std::to_wstring(i) + Suffix : Menu(L"DISABLE") });
            return Result;
        };
        auto Refresh = ConfigureChoices(this->RefreshMenu(), L"AutoRefresh", 10,
            Times(SiO2::DiskInfo::RefreshMinutes, L"MINUTE", true),
            [Weak](int Value) { if (auto Page = Weak.get()) Page->SetRefreshTimer(Value); });
        this->SetRefreshTimer(Refresh);
        this->m_DetectionDelay = ConfigureChoices(this->DetectionMenu(), L"AutoDetection", 0,
            Times(SiO2::DiskInfo::DetectionSeconds, L"SECOND", true), [Weak](int Value)
            {
                if (auto Page = Weak.get())
                {
                    Page->m_DetectionDelay = Value;
                    ::KillTimer(Page->m_WindowHandle, SiO2::DiskInfo::DetectionTimer);
                }
            });
        ConfigureChoices(this->WaitMenu(), L"StartupWaitTime", SiO2::DiskInfo::DefaultStartupWait,
            Times(SiO2::DiskInfo::StartupWaitSeconds, L"SECOND", false), [](int) {});
        ConfigureChoices(this->ResidentMenu(), Flags::ResidentMinimize.Key, Flags::ResidentMinimize.Default,
            { { 0, Menu(L"HIDE") }, { 1, Menu(L"MINIMIZE") } }, [](int) {});
        this->m_Data.Fahrenheit = ConfigureChoices(this->TemperatureMenu(), L"Fahrenheit", 0,
            { { 0, Menu(L"CELSIUS") }, { 1, Menu(L"FAHRENHEIT") } }, [Weak](int Value)
            {
                if (auto Page = Weak.get())
                {
                    Page->m_Data.Fahrenheit = Value != 0;
                    Page->UpdateDrives();
                }
            }) != 0;
        std::vector<MenuChoice> RawFormats;
        for (auto Label : SiO2::DiskInfo::RawValueFormats)
            RawFormats.push_back({ static_cast<int>(RawFormats.size()), Label });
        this->m_Data.RawFormat = ConfigureChoices(this->RawMenu(), L"RawValues", 0, RawFormats,
            [Weak](int Value)
            {
                if (auto Page = Weak.get())
                {
                    Page->m_Data.RawFormat = Value;
                    Page->SelectDisk(Page->m_Selected);
                }
            });
        this->m_DriveCount = ConfigureChoices(this->DriveCountMenu(), L"DriveMenu", 8,
            { { 8, L"8" }, { 16, L"16" } }, [Weak](int Value)
            {
                if (auto Page = Weak.get())
                {
                    Page->m_DriveCount = Value;
                    Page->SelectDisk(Page->m_Selected);
                }
            });
        auto Rescan = [Weak](int) { if (auto Page = Weak.get()) Page->ReadDisks(true); };
        ConfigureChoices(this->SortMenu(), Flags::SortDriveLetter.Key, Flags::SortDriveLetter.Default,
            { { 0, Menu(L"PHYSICAL_DRIVE_ID") }, { 1, Menu(L"DRIVE_LETTER") } }, Rescan);
        ConfigureChoices(this->CsmiMenu(), L"CsmiType", 1,
            { { 1, Menu(L"ENABLE_AUTO") }, { 2, Menu(L"ENABLE_RAID") },
              { 3, Menu(L"ENABLE_ALL") }, { 0, Menu(L"DISABLE") } }, Rescan);
        std::vector<MenuChoice> Zoom;
        for (int Value : SiO2::DiskInfo::ZoomPercentages)
            Zoom.push_back({ Value, std::to_wstring(Value) + L"%" });
        Zoom.push_back({ 0, Menu(L"AUTO") });
        this->m_Zoom = ConfigureChoices(this->ZoomMenu(), L"ZoomType", 0, Zoom, [Weak](int Value)
            {
                if (auto Page = Weak.get())
                {
                    Page->m_Zoom = Value;
                    Page->ResizeDashboard();
                }
            });
        ConfigureChoices(this->AppearanceMenu(), L"Theme", 0,
            { { 0, Menu(L"AUTO") }, { 1, L"Light" }, { 2, L"Dark" } }, [Weak](int Value)
            {
                if (auto Page = Weak.get())
                    SiO2::DiskInfo::ApplyTheme(*Page, static_cast<winrt::ElementTheme>(Value));
            });
        this->UpdateLayoutScale();
    }

    void MainPage::UpdateTargets()
    {
        auto Items = this->TargetMenu().Items();
        constexpr UINT Offset = 3; // Target all, target none, separator.
        while (Items.Size() > Offset + this->m_Data.Count()) Items.RemoveAtEnd();
        for (UINT i = 0; i < this->m_Data.Count(); ++i)
        {
            if (Items.Size() == Offset + i)
            {
                winrt::ToggleMenuFlyoutItem Item;
                winrt::AutomationProperties::SetAutomationId(Item, std::format(L"TargetDisk{}", i));
                Item.Click([Weak = this->get_weak(), i](winrt::IInspectable const& sender, winrt::RoutedEventArgs const&)
                {
                    auto Page = Weak.get();
                    auto Item = sender.as<winrt::ToggleMenuFlyoutItem>();
                    if (!Page || Page->m_Reading || Page->m_DialogOpen || !Page->m_Data.SetTarget(i, Item.IsChecked()))
                        Item.IsChecked(!Item.IsChecked());
                });
                Items.Append(Item);
            }
            auto Item = Items.GetAt(Offset + i).as<winrt::ToggleMenuFlyoutItem>();
            Item.Text(this->m_Data.DiskName(i));
            Item.IsChecked(this->m_Data.IsTarget(i));
        }
    }

    void MainPage::OnViewportChanged(winrt::IInspectable const&, winrt::SizeChangedEventArgs const&)
    {
        this->UpdateLayoutScale();
    }

    SIZE MainPage::ClientSize(bool Minimum) const
    {
        if (Minimum) return { 760, this->m_HideSmart ? 404 : 484 };
        int Percent = this->m_Zoom ? this->m_Zoom : 100;
        return { 8 * Percent, 44 + ::MulDiv(this->m_HideSmart ? 360 : 660, Percent, 100) };
    }

    void MainPage::ResizeDashboard()
    {
        auto Window = this->m_WindowHandle;
        if (::IsZoomed(Window))
        {
            this->UpdateLayoutScale();
            return;
        }
        MONITORINFO Monitor = {};
        Monitor.cbSize = sizeof(Monitor);
        ::GetMonitorInfoW(::MonitorFromWindow(Window, MONITOR_DEFAULTTONEAREST), &Monitor);
        auto Work = Monitor.rcWork;
        RECT Old = {};
        ::GetWindowRect(Window, &Old);
        auto Client = this->ClientSize();
        auto Size = SiO2::DiskInfo::GetWindowSize(Window, Client.cx, Client.cy);
        auto Width = (std::min)(Size.cx, Work.right - Work.left);
        auto Height = (std::min)(Size.cy, Work.bottom - Work.top);
        ::SetWindowPos(Window, nullptr, std::clamp(Old.left, Work.left, Work.right - Width),
            std::clamp(Old.top, Work.top, Work.bottom - Height), Width, Height, SWP_NOACTIVATE | SWP_NOZORDER);
        this->UpdateLayoutScale();
    }

    void MainPage::UpdateLayoutScale()
    {
        // Stretch up to the reading width, then let XAML center the menu and
        // dashboard together. Only the dashboard itself is scaled.
        double Factor = this->m_Zoom ? this->m_Zoom / 100.0 : 1.0;
        this->ContentColumn().MaxWidth(960.0 * Factor);
        auto View = this->Viewport();
        if (!View || View.ActualWidth() <= 0 || View.ActualHeight() <= 0) return;
        double Width = (std::max)(760.0, View.ActualWidth() / Factor);
        double Height = (std::max)(this->m_HideSmart ? 360.0 : 440.0, View.ActualHeight() / Factor);
        this->Dashboard().Width(Width);
        this->Dashboard().Height(Height);
        this->Scale().ScaleX(Factor);
        this->Scale().ScaleY(Factor);
        this->Extent().Width(Width * Factor);
        this->Extent().Height(Height * Factor);
    }

    void MainPage::SetRefreshTimer(int Minutes)
    {
        ::KillTimer(this->m_WindowHandle, SiO2::DiskInfo::RefreshTimer);
        if (Minutes) ::SetTimer(this->m_WindowHandle, SiO2::DiskInfo::RefreshTimer, Minutes * 60000, nullptr);
    }

    void MainPage::ShowError(const std::wstring& Message)
    {
        this->ErrorMessage().Content(winrt::box_value(L"⚠  " + Message + L"   ×"));
        this->ErrorMessage().Visibility(winrt::Visibility::Visible);
    }

    winrt::fire_and_forget MainPage::Save(bool Image)
    {
        if (!Image && !this->m_Data.Count()) co_return;
        this->m_DialogOpen = true;
        auto Strong = this->get_strong();
        // Let the invoking menu dismiss before entering the shell's modal loop.
        co_await winrt::resume_foreground(this->Dispatcher());
        if (this->m_Exiting) co_return;
        if (!SiO2::DiskInfo::SaveReport(this->m_WindowHandle, this->m_Data, Image))
        {
            this->ShowError(this->m_Data.MenuText(Image ? L"SAVE_IMAGE" : L"SAVE_TEXT"));
        }
        this->m_DialogOpen = false;
    }

    void MainPage::ExitApplication()
    {
        this->m_Exiting = true;
        ::PostMessageW(this->m_WindowHandle, WM_CLOSE, 0, 0);
    }

    bool MainPage::HandleMessage(UINT Message, WPARAM wParam, LPARAM lParam)
    {
        static const UINT TaskbarCreated = ::RegisterWindowMessageW(L"TaskbarCreated");
        HWND Window = this->m_WindowHandle;
        if (!Window) return false;
        if (Message == WM_DESTROY)
        {
            this->m_Exiting = true;
            if (this->m_Resident) SiO2::DiskInfo::SetResident(Window, false);
            if (this->m_Notification) ::UnregisterDeviceNotification(this->m_Notification);
            this->m_Gadget.Close();
            return false;
        }
        if (this->m_Exiting) return false;
        if (Message == WM_DEVICECHANGE && this->m_DetectionDelay &&
            (wParam == DBT_DEVICEARRIVAL || wParam == DBT_DEVICEREMOVECOMPLETE))
        {
            ::SetTimer(Window, SiO2::DiskInfo::DetectionTimer, this->m_DetectionDelay * 1000, nullptr);
        }
        if (Message == WM_TIMER && (wParam == SiO2::DiskInfo::RefreshTimer || wParam == SiO2::DiskInfo::DetectionTimer))
        {
            bool Rescan = wParam == SiO2::DiskInfo::DetectionTimer;
            if (this->m_Reading || this->m_DialogOpen || !::IsWindowEnabled(Window)) return true;
            if (Rescan)
            {
                ::KillTimer(Window, wParam);
                if (!this->m_DetectionDelay) return true;
            }
            this->ReadDisks(Rescan, true);
            return true;
        }
        if (!this->m_Resident) return false;
        if (Message == TaskbarCreated && !SiO2::DiskInfo::SetResident(Window, true))
        {
            this->m_Resident = false;
            this->ResidentItem().IsChecked(false);
            ::ShowWindow(Window, ::IsIconic(Window) ? SW_RESTORE : SW_SHOW);
        }
        if (Message == WM_CLOSE || (Message == WM_SYSCOMMAND && (wParam & 0xFFF0) == SC_MINIMIZE))
        {
            ::ShowWindow(Window, SiO2::DiskInfo::ReadFlag(Flags::ResidentMinimize) ? SW_MINIMIZE : SW_HIDE);
            return true;
        }
        if (Message == SiO2::DiskInfo::TrayMessage && !this->m_DialogOpen)
        {
            using SiO2::DiskInfo::TrayCommand;
            TrayCommand Command = {};
            if (lParam == WM_LBUTTONUP) Command = TrayCommand::Show;
            if (lParam == WM_RBUTTONUP) Command = SiO2::DiskInfo::ShowTrayMenu(Window, this->m_Data, this->m_Reading);
            switch (Command)
            {
            case TrayCommand::Show:
                // SW_RESTORE would unmaximize a window that was only hidden.
                ::ShowWindow(Window, ::IsIconic(Window) ? SW_RESTORE : SW_SHOW);
                ::SetForegroundWindow(Window);
                break;
            case TrayCommand::Refresh: this->ReadDisks(false); break;
            case TrayCommand::Rescan: this->ReadDisks(true); break;
            case TrayCommand::Exit: this->ExitApplication(); break;
            }
            return true;
        }
        return false;
    }
}
